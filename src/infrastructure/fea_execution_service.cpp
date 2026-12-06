#include "hsa/fea_execution_service.hpp"
#include "hsa/csv_io.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <unordered_map>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace hsa {

FEAExecutionService::FEAExecutionService() {
    detectSolver();
}

bool FEAExecutionService::detectSolver() {
    // Check ccx_i8 first (spooles-based, known working), then ccx
    const std::vector<std::string> candidates = {
        "ccx_i8.exe", "ccx_i8", "ccx.exe", "ccx"};
    for (const auto& name : candidates) {
        std::error_code ec;
        // Check common MSYS2 locations
        std::vector<std::filesystem::path> searchPaths = {
            "D:/msys/ucrt64/bin/" + name,
            "C:/msys64/ucrt64/bin/" + name,
            "D:/msys64/ucrt64/bin/" + name,
            name};
        for (const auto& p : searchPaths) {
            if (std::filesystem::exists(p, ec)) {
                ccxPath_ = p;
                ccxAvailable_ = true;
                break;
            }
        }
        if (ccxAvailable_) break;
    }

    // Check gmsh
    for (const auto& name : std::vector<std::string>{"gmsh.exe", "gmsh"}) {
        std::error_code ec;
        std::vector<std::filesystem::path> searchPaths = {
            "D:/msys/ucrt64/bin/" + name,
            "C:/msys64/ucrt64/bin/" + name,
            "D:/msys64/ucrt64/bin/" + name,
            name};
        for (const auto& p : searchPaths) {
            if (std::filesystem::exists(p, ec)) {
                gmshPath_ = p;
                break;
            }
        }
        if (!gmshPath_.empty()) break;
    }

    if (ccxAvailable_) {
        ccxVersion_ = "calculix (ccx)";
    }
    return ccxAvailable_;
}

bool FEAExecutionService::solverAvailable() const { return ccxAvailable_; }

std::string FEAExecutionService::solverVersion() const { return ccxVersion_; }

std::string FEAExecutionService::solverPath() const {
    return ccxAvailable_ ? ccxPath_.string() : std::string{};
}

std::string FEAExecutionService::mesherPath() const {
    return gmshPath_.empty() ? std::string{} : gmshPath_.string();
}

bool FEAExecutionService::mesherAvailable() const { return !gmshPath_.empty(); }

std::string FEAExecutionService::runProcess(
    const std::vector<std::string>& args,
    const std::filesystem::path& workDir) const {
    std::string output;

#ifdef _WIN32
    auto utf8ToWide = [](const std::string& text) {
        if (text.empty()) return std::wstring{};
        const int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                                               static_cast<int>(text.size()), nullptr, 0);
        if (length <= 0) return std::wstring{};
        std::wstring converted(static_cast<std::size_t>(length), L'\0');
        if (MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                                static_cast<int>(text.size()), converted.data(), length) <= 0) {
            return std::wstring{};
        }
        return converted;
    };

    // Build command line
    std::string cmd;
    for (const auto& arg : args) {
        if (!cmd.empty()) cmd += " ";
        std::string quoted = "\"";
        for (char ch : arg) {
            if (ch == '"') quoted += "\\\"";
            else quoted += ch;
        }
        quoted += "\"";
        cmd += quoted;
    }

    SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE hRead, hWrite;
    if (!CreatePipe(&hRead, &hWrite, &sa, 0)) return output;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
    STARTUPINFOW si = {};
    si.cb = sizeof(STARTUPINFOW);
#pragma GCC diagnostic pop
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = hRead;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;

    PROCESS_INFORMATION pi = {};
    std::wstring wcmd = utf8ToWide(cmd);
    std::wstring wapp = args.empty() ? std::wstring{} : utf8ToWide(args.front());
    std::wstring wdir;
    if (!workDir.empty()) {
        wdir = workDir.wstring();
    }

    if (!wcmd.empty() && !wapp.empty() &&
        CreateProcessW(wapp.c_str(), wcmd.data(), nullptr, nullptr, TRUE,
                       CREATE_NO_WINDOW, nullptr,
                       wdir.empty() ? nullptr : wdir.c_str(), &si, &pi)) {
        CloseHandle(hWrite);
        char buffer[4096];
        DWORD read = 0;
        // Read available output without blocking indefinitely.
        // ccx typically writes results to files, not stdout; the pipe closes
        // when the process exits, at which point ReadFile returns 0.
        while (true) {
            DWORD avail = 0;
            if (!PeekNamedPipe(hRead, nullptr, 0, nullptr, &avail, nullptr)) {
                break;  // pipe broken
            }
            if (avail > 0) {
                if (!ReadFile(hRead, buffer, sizeof(buffer) - 1, &read, nullptr) ||
                    read == 0) {
                    break;
                }
                buffer[read] = '\0';
                output += buffer;
            } else {
                // No data available; check if process has exited.
                DWORD exitCode = 0;
                if (GetExitCodeProcess(pi.hProcess, &exitCode) &&
                    exitCode != STILL_ACTIVE) {
                    // Process exited; drain any remaining data.
                    if (PeekNamedPipe(hRead, nullptr, 0, nullptr, &avail, nullptr) &&
                        avail > 0) {
                        continue;
                    }
                    break;
                }
                // Small sleep to avoid busy-waiting.
                Sleep(10);
            }
        }
        WaitForSingleObject(pi.hProcess, 300000);  // 5 minute max
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
    CloseHandle(hRead);
#else
    // POSIX fallback
    (void)args;
    (void)workDir;
#endif
    return output;
}

Result<FEARun> FEAExecutionService::runSingle(const FEARun& run,
                                              const std::filesystem::path& workDir,
                                              const std::filesystem::path& inpFile)
    const {
    if (!ccxAvailable_) {
        return fail<FEARun>(ErrorCode::InternalError,
                            "CalculiX solver (ccx) not found");
    }

    FEARun result = run;
    result.status = FEAStatus::Running;

    // Determine the inp file to use: explicit path overrides naming convention
    std::filesystem::path inpFull;
    if (!inpFile.empty()) {
        inpFull = inpFile;
    } else {
        // Naming convention: plate_<fillet|nofillet>_<2.0|1.0|0.5>.inp
        std::string tag = run.with_fillet ? "fillet" : "nofillet";
        std::string meshName;
        switch (run.mesh) {
            case FEMeshDensity::Coarse:  meshName = "2.0"; break;
            case FEMeshDensity::Medium:  meshName = "1.0"; break;
            case FEMeshDensity::Refined: meshName = "0.5"; break;
        }
        inpFull = workDir / ("plate_" + tag + "_" + meshName + ".inp");
    }

    if (!std::filesystem::exists(inpFull)) {
        return fail<FEARun>(ErrorCode::InputDataError,
                            "Input deck not found: " + inpFull.string());
    }

    result.inp_path = inpFull.string();
    auto inpHash = sha256FileHex(inpFull);
    result.inp_sha256 = inpHash ? inpHash.value() : std::string{};

    // Derive output names from the inp file stem
    std::string stem = inpFull.stem().string();
    std::string frdName = stem + ".frd";
    std::string staName = stem + ".sta";

    // Run: ccx_i8 -i <jobname> (without .inp extension)
    std::string jobName = stem;
    std::vector<std::string> args = {ccxPath_.string(), "-i", jobName};
    result.ccx_stdout = runProcess(args, workDir);

    // Get exit code via .sta and .frd file existence
    auto staFull = workDir / staName;
    if (std::filesystem::exists(staFull)) {
        result.sta_path = staFull.string();
        result.ccx_exit_code = 0;
    } else {
        result.ccx_exit_code = -1;
    }

    auto frdFull = workDir / frdName;
    if (std::filesystem::exists(frdFull)) {
        result.frd_path = frdFull.string();
        auto frdHash = sha256FileHex(frdFull);
        result.frd_sha256 = frdHash ? frdHash.value() : std::string{};
        result.ccx_exit_code = 0;
        result.status = FEAStatus::Completed;
        result.notes.push_back("CalculiX job completed successfully");
    } else {
        result.status = FEAStatus::Failed;
        result.warnings.push_back("No .frd output file produced");
        return ok(result);
    }

    return ok(result);
}

Result<FEARun> FEAExecutionService::runCalculix(
    const std::filesystem::path& inpFile, const FEARun& run) const {
    if (!std::filesystem::exists(inpFile)) {
        return fail<FEARun>(ErrorCode::InputDataError,
                            "Input file not found: " + inpFile.string());
    }
    return runSingle(run, inpFile.parent_path(), inpFile);
}

Result<std::vector<FEAStressSample>> FEAExecutionService::parseFrdStress(
    const std::filesystem::path& frdFile,
    const std::vector<int>& nodeTags) const {
    std::vector<FEAStressSample> samples;
    samples.reserve(nodeTags.size());

    if (!std::filesystem::exists(frdFile)) {
        return fail<std::vector<FEAStressSample>>(
            ErrorCode::InputDataError, "FRD file not found: " + frdFile.string());
    }

    std::ifstream f(frdFile, std::ios::binary);
    if (!f) {
        return fail<std::vector<FEAStressSample>>(
            ErrorCode::InputDataError, "Cannot open FRD file: " + frdFile.string());
    }

    std::string content((std::istreambuf_iterator<char>(f)),
                        std::istreambuf_iterator<char>());

    // Find the -4 STRESS section
    size_t stressPos = content.find("-4  STRESS");
    if (stressPos == std::string::npos) {
        stressPos = content.find("-4 STRESS");
    }
    if (stressPos == std::string::npos) {
        return fail<std::vector<FEAStressSample>>(
            ErrorCode::NumericalError, "No STRESS section found in FRD file");
    }

    // Build a lookup set for requested node tags
    std::set<int> wanted(nodeTags.begin(), nodeTags.end());

    // Parse lines after the STRESS header
    // Format:
    //   -4  STRESS      6    1      (section header)
    //   -5  SXX         1    4    1    1   (component headers - skip)
    //   ... (up to 6 component header lines)
    //   -1 <node> <S11> <S22> <S33> <S12> <S13> <S23>   (data lines)
    // Values are in scientific notation and may be concatenated (e.g. "2-4.5E+02")
    std::istringstream iss(content.substr(stressPos));
    std::string line;
    bool inStressBlock = false;
    int componentHeaderCount = 0;

    while (std::getline(iss, line)) {
        if (!inStressBlock) {
            if (line.find("STRESS") != std::string::npos) {
                // Check this is the -4 STRESS header (not -5 component headers)
                size_t first = line.find_first_not_of(" \t");
                if (first != std::string::npos &&
                    line.compare(first, 2, "-4") == 0) {
                    inStressBlock = true;
                }
            }
            continue;
        }

        // Component header lines start with -5, skip them
        if (line.size() >= 2 && line[0] == '-' && line[1] == '5') {
            componentHeaderCount++;
            if (componentHeaderCount >= 6) {
                // After all 6 component headers, data lines follow
                inStressBlock = true;  // already true
            }
            continue;
        }

        // Data lines start with -1 followed by node tag and 6 stress values
        // Lines may have leading whitespace: " -1         1 5.74E+03 ..."
        // Trim leading whitespace
        size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos) continue;
        char c0 = line[first];
        char c1 = (first + 1 < line.size()) ? line[first + 1] : '\0';

        // Component header lines start with -5, skip them
        if (c0 == '-' && c1 == '5') {
            componentHeaderCount++;
            if (componentHeaderCount >= 6) {
                // After all 6 component headers, data lines follow
            }
            continue;
        }

        // Data lines start with -1
        if (c0 == '-' && c1 == '1') {
            // Remove everything up to and including "-1" and trim
            std::string data = line.substr(first + 2);
            size_t start = data.find_first_not_of(" \t");
            if (start == std::string::npos) continue;
            data = data.substr(start);

            // Parse node tag (first integer)
            std::istringstream ls(data);
            int nodeTag = 0;
            if (!(ls >> nodeTag)) continue;

            if (wanted.find(nodeTag) == wanted.end()) continue;

            // Parse 6 stress values from the remainder
            // Values may be concatenated like "2-4.51257E+02"
            std::string rest;
            std::getline(ls, rest);

            double vals[6] = {0, 0, 0, 0, 0, 0};
            int valCount = 0;
            size_t pos = 0;
            while (valCount < 6 && pos < rest.size()) {
                // Skip whitespace
                while (pos < rest.size() && (rest[pos] == ' ' || rest[pos] == '\t'))
                    pos++;
                if (pos >= rest.size()) break;

                // Find the end of this number: next digit preceded by - or end
                // A number in scientific notation looks like: -?\d+\.\d+E[+-]?\d+
                // The next number starts with - or digit after the E[+-]\d+ part
                size_t end = pos;
                // Skip optional leading -
                if (rest[end] == '-' || rest[end] == '+') end++;
                // Skip digits and decimal point
                while (end < rest.size() &&
                       (std::isdigit(rest[end]) || rest[end] == '.'))
                    end++;
                // Skip exponent part
                if (end < rest.size() && (rest[end] == 'E' || rest[end] == 'e')) {
                    end++;
                    if (end < rest.size() && (rest[end] == '-' || rest[end] == '+'))
                        end++;
                    while (end < rest.size() && std::isdigit(rest[end]))
                        end++;
                }
                if (end == pos) break;  // no number found

                try {
                    vals[valCount] = std::stod(rest.substr(pos, end - pos));
                } catch (...) {
                    vals[valCount] = 0.0;
                }
                valCount++;
                pos = end;
            }

            FEAStressSample sample;
            sample.node_tag = nodeTag;
            sample.s11_mpa = valCount > 0 ? vals[0] : 0.0;
            sample.s22_mpa = valCount > 1 ? vals[1] : 0.0;
            sample.s33_mpa = valCount > 2 ? vals[2] : 0.0;
            sample.s12_mpa = valCount > 3 ? vals[3] : 0.0;
            sample.s13_mpa = valCount > 4 ? vals[4] : 0.0;
            sample.s23_mpa = valCount > 5 ? vals[5] : 0.0;
            samples.push_back(sample);
        } else if (c0 == '-') {
            // Other record types (-2, -3, etc.) end the stress block
            break;
        }
    }

    if (samples.empty()) {
        return fail<std::vector<FEAStressSample>>(
            ErrorCode::NumericalError,
            "No stress data found for requested nodes in FRD file");
    }

    return ok(samples);
}

    std::vector<FEARun> FEAExecutionService::twelveRunDefinitions(
        const std::filesystem::path& /*baseDir*/) const {
    std::vector<FEARun> runs;
    runs.reserve(12);

    struct RunDef {
        int number;
        FEMeshDensity mesh;
        bool fillet;
        std::string method;
        std::string distance;
    };

    const std::vector<RunDef> defs = {
        {1, FEMeshDensity::Coarse,  true,  "linear", "nominal"},
        {2, FEMeshDensity::Coarse,  false, "linear", "nominal"},
        {3, FEMeshDensity::Medium,  true,  "linear", "nominal"},
        {4, FEMeshDensity::Medium,  false, "linear", "nominal"},
        {5, FEMeshDensity::Refined, true,  "linear", "nominal"},
        {6, FEMeshDensity::Refined, false, "linear", "nominal"},
        {7, FEMeshDensity::Medium,  true,  "quadratic", "nominal"},
        {8, FEMeshDensity::Medium,  false, "quadratic", "nominal"},
        {9, FEMeshDensity::Medium,  true,  "linear", "lower"},
        {10, FEMeshDensity::Medium, true,  "linear", "upper"},
        {11, FEMeshDensity::Medium, true,  "quadratic", "lower"},
        {12, FEMeshDensity::Medium, true,  "quadratic", "upper"},
    };

    for (const auto& d : defs) {
        FEARun run;
        run.run_number = d.number;
        run.mesh = d.mesh;
        run.with_fillet = d.fillet;
        run.method = d.method;
        run.distance = d.distance;
        run.status = FEAStatus::Pending;
        runs.push_back(run);
    }
    return runs;
}

Result<FEAStudy> FEAExecutionService::runTwelveRunExperiment(
    const std::filesystem::path& experimentDir) const {
    if (!ccxAvailable_) {
        return fail<FEAStudy>(ErrorCode::InternalError,
                              "CalculiX solver not available");
    }

    FEAStudy study;
    study.title = "Twelve-run experimental matrix";
    study.description =
        "Mesh x Weld x Method x Distance sensitivity study per thesis Chapter 6";

    auto runs = twelveRunDefinitions(experimentDir);
    std::vector<FEARun> completed;

    for (auto& run : runs) {
        auto result = runSingle(run, experimentDir, {});
        if (result) {
            completed.push_back(result.value());
        } else {
            run.status = FEAStatus::Failed;
            run.warnings.push_back(result.error().message);
            completed.push_back(run);
        }
    }

    study.runs = std::move(completed);
    return ok(study);
}

// ---------------------------------------------------------------------------
// Complete mesh study: Gmsh -> .inp -> CalculiX -> parse FRD
// ---------------------------------------------------------------------------

Result<FEAResultData> FEAExecutionService::runMeshStudy(
    const std::filesystem::path& geoFile,
    const std::filesystem::path& workDir) const {
    if (!ccxAvailable_) {
        return fail<FEAResultData>(ErrorCode::InternalError,
                                   "CalculiX solver not available");
    }
    if (!mesherAvailable()) {
        return fail<FEAResultData>(ErrorCode::InternalError,
                                   "Gmsh mesher not available");
    }
    if (!std::filesystem::exists(geoFile)) {
        return fail<FEAResultData>(ErrorCode::InputDataError,
                                   "Geometry file not found: " + geoFile.string());
    }

    std::error_code ec;
    std::filesystem::create_directories(workDir, ec);

    // Step 1: Gmsh -> .inp (CalculiX format)
    auto inpPath = workDir / "study.inp";
    auto gmshResult = runGmsh(geoFile, inpPath, "inp");
    if (!gmshResult) {
        return fail<FEAResultData>(gmshResult.error().code,
                                   "Gmsh failed: " + gmshResult.error().message);
    }

    // Step 2: Run CalculiX
    FEARun run;
    run.mesh = FEMeshDensity::Medium;
    run.with_fillet = true;
    run.method = "linear";
    run.distance = "nominal";
    run.status = FEAStatus::Pending;

    auto calcResult = runCalculix(inpPath, run);
    if (!calcResult) {
        return fail<FEAResultData>(calcResult.error().code,
                                   "CalculiX failed: " + calcResult.error().message);
    }

    auto& solvedRun = calcResult.value();
    if (solvedRun.status != FEAStatus::Completed) {
        return fail<FEAResultData>(ErrorCode::NumericalError,
                                   "CalculiX did not complete (exit code " +
                                   std::to_string(solvedRun.ccx_exit_code) + ")");
    }

    // Step 3: Parse FRD
    std::filesystem::path frdPath;
    if (!solvedRun.frd_path.empty()) {
        frdPath = solvedRun.frd_path;
    } else {
        // Derive from inp stem
        frdPath = workDir / (inpPath.stem().string() + ".frd");
    }

    auto parseResult = parseFrdFull(frdPath);
    if (!parseResult) {
        return fail<FEAResultData>(parseResult.error().code,
                                   "FRD parse failed: " + parseResult.error().message);
    }

    return ok(parseResult.value());
}

// ---------------------------------------------------------------------------
// Full FRD parser: nodes, elements, displacements, stress tensor
// ---------------------------------------------------------------------------

namespace {

// Parse a CalculiX scientific-notation number that may be concatenated with
// the next value (e.g. "1.5E+02-3.2E+01"). Returns the parsed value and the
// position after the number.
bool parseSciNumber(const std::string& s, size_t& pos, double& out) {
    // Skip leading whitespace
    while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos])))
        ++pos;
    if (pos >= s.size()) return false;

    size_t start = pos;
    // Optional sign
    if (s[pos] == '+' || s[pos] == '-') ++pos;
    // Digits before decimal point
    while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
    // Optional decimal point and digits
    if (pos < s.size() && s[pos] == '.') {
        ++pos;
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
    }
    // Optional exponent
    if (pos < s.size() && (s[pos] == 'E' || s[pos] == 'e')) {
        ++pos;
        if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) ++pos;
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
    }
    if (pos == start) return false;  // no characters consumed
    try {
        out = std::stod(s.substr(start, pos - start));
    } catch (...) {
        return false;
    }
    return true;
}

std::vector<double> parseNumbersLine(const std::string& line) {
    std::vector<double> vals;
    size_t pos = 0;
    while (pos < line.size()) {
        double v = 0.0;
        if (!parseSciNumber(line, pos, v)) break;
        vals.push_back(v);
    }
    return vals;
}

} // namespace

Result<FEAResultData> FEAExecutionService::parseFrdFull(
    const std::filesystem::path& frdFile) const {
    FEAResultData data;

    if (!std::filesystem::exists(frdFile)) {
        return fail<FEAResultData>(ErrorCode::InputDataError,
                                   "FRD file not found: " + frdFile.string());
    }

    std::ifstream f(frdFile, std::ios::binary);
    if (!f) {
        return fail<FEAResultData>(ErrorCode::InputDataError,
                                   "Cannot open FRD file: " + frdFile.string());
    }

    std::string content((std::istreambuf_iterator<char>(f)),
                        std::istreambuf_iterator<char>());

    std::istringstream iss(content);
    std::string line;

    enum class Section { None, Nodes, Elements, Disp, Stress };
    Section section = Section::None;

    while (std::getline(iss, line)) {
        // Detect section headers
        if (line.find("2C") != std::string::npos &&
            line.find_first_not_of(" \t") != std::string::npos &&
            line.compare(line.find_first_not_of(" \t"), 2, "2C") == 0) {
            section = Section::Nodes;
            continue;
        }
        if (line.find("3C") != std::string::npos &&
            line.find_first_not_of(" \t") != std::string::npos &&
            line.compare(line.find_first_not_of(" \t"), 2, "3C") == 0) {
            section = Section::Elements;
            continue;
        }
        if (line.find("DISP") != std::string::npos &&
            line.find("-4") != std::string::npos) {
            section = Section::Disp;
            continue;
        }
        if (line.find("STRESS") != std::string::npos &&
            line.find("-4") != std::string::npos) {
            section = Section::Stress;
            continue;
        }
        if (line.find("-3") != std::string::npos) {
            section = Section::None;
            continue;
        }

        size_t first = line.find_first_not_of(" \t");
        if (first == std::string::npos) continue;

        switch (section) {
        case Section::Nodes: {
            // Format: -1 <node_id> <x> <y> <z>
            if (line[first] == '-' && first + 1 < line.size() && line[first + 1] == '1') {
                auto nums = parseNumbersLine(line.substr(first + 2));
                if (nums.size() >= 4) {
                    FEANode n;
                    n.id = static_cast<int>(nums[0]);
                    n.x = nums[1];
                    n.y = nums[2];
                    n.z = nums[3];
                    data.nodes[n.id] = n;
                }
            }
            break;
        }
        case Section::Elements: {
            // Format: -1 <elem_id> <type> ... then -2 <node1> <node2> ...
            if (line[first] == '-' && first + 1 < line.size() && line[first + 1] == '1') {
                auto nums = parseNumbersLine(line.substr(first + 2));
                if (nums.size() >= 2) {
                    FEAElement elem;
                    elem.id = static_cast<int>(nums[0]);
                    elem.type = static_cast<int>(nums[1]);
                    data.elements[elem.id] = elem;
                }
            } else if (line[first] == '-' && first + 1 < line.size() && line[first + 1] == '2') {
                // Continuation line for element connectivity
                // We need the last element being built; track via a temporary
                auto nums = parseNumbersLine(line.substr(first + 2));
                // Find the most recently added element without full connectivity
                // This is a simplification: we store pending connectivity per element
                // by looking at the last element in the map that has incomplete data
                if (!data.elements.empty()) {
                    auto it = std::prev(data.elements.end());
                    // Only add connectivity if this element doesn't have enough nodes yet
                    const int expectedNodes = (it->second.type == 4) ? 20 : 8;
                    if (static_cast<int>(it->second.connectivity.size()) < expectedNodes) {
                        for (double v : nums) {
                            it->second.connectivity.push_back(static_cast<int>(v));
                        }
                    }
                }
            }
            break;
        }
        case Section::Disp: {
            // Format: -1 <node_id> <ux> <uy> <uz>
            if (line[first] == '-' && first + 1 < line.size() && line[first + 1] == '1') {
                auto nums = parseNumbersLine(line.substr(first + 2));
                if (nums.size() >= 4) {
                    FEADisplacement d;
                    d.node_id = static_cast<int>(nums[0]);
                    d.ux = nums[1];
                    d.uy = nums[2];
                    d.uz = nums[3];
                    data.displacements[d.node_id] = d;
                }
            }
            break;
        }
        case Section::Stress: {
            // Skip component header lines starting with -5
            if (line[first] == '-' && first + 1 < line.size() && line[first + 1] == '5') {
                continue;
            }
            // Data lines: -1 <node_id> <S11> <S22> <S33> <S12> <S13> <S23>
            if (line[first] == '-' && first + 1 < line.size() && line[first + 1] == '1') {
                auto nums = parseNumbersLine(line.substr(first + 2));
                if (nums.size() >= 7) {
                    FEAStressResult s;
                    s.node_id = static_cast<int>(nums[0]);
                    s.s11_mpa = nums[1];
                    s.s22_mpa = nums[2];
                    s.s33_mpa = nums[3];
                    s.s12_mpa = nums[4];
                    s.s13_mpa = nums[5];
                    s.s23_mpa = nums[6];
                    data.stresses[s.node_id] = s;
                }
            }
            break;
        }
        default:
            break;
        }
    }

    if (data.nodes.empty()) {
        return fail<FEAResultData>(ErrorCode::NumericalError,
                                   "No nodes found in FRD file");
    }

    return ok(data);
}

Result<std::string> FEAExecutionService::runGmsh(
    const std::filesystem::path& geoFile,
    const std::filesystem::path& outFile,
    const std::string& format) const {
    if (gmshPath_.empty()) {
        return fail<std::string>(ErrorCode::InternalError,
                                 "Gmsh not available");
    }
    if (!std::filesystem::exists(geoFile)) {
        return fail<std::string>(ErrorCode::InputDataError,
                                 "Geometry file not found: " + geoFile.string());
    }

    std::vector<std::string> args = {
        gmshPath_.string(),
        geoFile.string(),
        "-3",
        "-format",
        format,
        "-o",
        outFile.string()
    };

    std::string output = runProcess(args, geoFile.parent_path());

    if (!std::filesystem::exists(outFile)) {
        return fail<std::string>(ErrorCode::InternalError,
                                 "Gmsh did not produce output: " + outFile.string());
    }

    return ok(outFile.string());
}

} // namespace hsa
