#include "hsa/report.hpp"

#include "hsa/audit.hpp"
#include "hsa/serialization.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/version.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace hsa {
namespace {

using json = nlohmann::json;

std::string htmlEscape(const std::string& input) {
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&#39;"; break;
        default: out += c; break;
        }
    }
    return out;
}

std::string fmt(double value, int precision = 6) {
    if (!std::isfinite(value)) return "n/a";
    std::ostringstream out;
    out << std::setprecision(precision) << value;
    return out.str();
}

std::string fmtScientific(double value, int precision = 6) {
    if (!std::isfinite(value)) return "n/a";
    std::ostringstream out;
    out << std::scientific << std::setprecision(precision) << value;
    return out.str();
}

std::string provenanceLabel(DataOrigin origin) {
    switch (origin) {
    case DataOrigin::Analytical: return "Analytical verification";
    case DataOrigin::Synthetic: return "Synthetic demonstration data";
    case DataOrigin::CalculixFea: return "CalculiX-derived FEA data";
    case DataOrigin::IndependentBenchmark: return "Independent benchmark";
    case DataOrigin::Experimental: return "Experimental data";
    }
    return "Synthetic demonstration data";
}

std::string provenanceClass(DataOrigin origin) {
    switch (origin) {
    case DataOrigin::Analytical: return "analytical";
    case DataOrigin::Synthetic: return "synthetic";
    case DataOrigin::CalculixFea: return "fea";
    case DataOrigin::IndependentBenchmark: return "benchmark";
    case DataOrigin::Experimental: return "experimental";
    }
    return "synthetic";
}

struct Series {
    json x;
    json y;
};

Series downsample(const std::vector<double>& x, const std::vector<double>& y,
                  std::size_t maximum = 2000) {
    Series out;
    out.x = json::array();
    out.y = json::array();
    if (x.empty() || y.empty()) return out;
    const std::size_t count = std::min(x.size(), y.size());
    const std::size_t stride = std::max<std::size_t>(1, count / maximum);
    for (std::size_t i = 0; i < count; i += stride) {
        out.x.push_back(x[i]);
        out.y.push_back(y[i]);
    }
    if ((count - 1) % stride != 0) {
        out.x.push_back(x[count - 1]);
        out.y.push_back(y[count - 1]);
    }
    return out;
}

json layout(const std::string& xTitle, const std::string& yTitle, bool xLog = false,
            bool yLog = false) {
    json axis = {{"title", xTitle}, {"gridcolor", "#e4ebf1"}, {"zerolinecolor", "#c4d0db"}};
    if (xLog) axis["type"] = "log";
    json yaxis = {{"title", yTitle}, {"gridcolor", "#e4ebf1"}, {"zerolinecolor", "#c4d0db"}};
    if (yLog) yaxis["type"] = "log";
    return json{{"xaxis", axis},
                {"yaxis", yaxis},
                {"margin", {{"l", 66}, {"r", 24}, {"t", 24}, {"b", 56}}},
                {"paper_bgcolor", "#ffffff"},
                {"plot_bgcolor", "#ffffff"},
                {"font", {{"family", "Segoe UI Variable Text, Segoe UI, Arial, sans-serif"},
                          {"size", 12},
                          {"color", "#526174"}}},
                {"hovermode", "closest"},
                {"showlegend", true},
                {"legend", {{"orientation", "h"}, {"y", 1.08}}}};
}

std::string table(const std::vector<std::vector<std::string>>& rows,
                  const std::vector<std::string>& headers, const std::string& className = {}) {
    std::ostringstream out;
    out << "<table class=\"" << className << "\"><thead><tr>";
    for (const auto& header : headers) out << "<th>" << htmlEscape(header) << "</th>";
    out << "</tr></thead><tbody>";
    for (const auto& row : rows) {
        out << "<tr>";
        for (const auto& cell : row) out << "<td>" << cell << "</td>";
        out << "</tr>";
    }
    out << "</tbody></table>";
    return out.str();
}

std::string chartBlock(const std::string& id, const std::string& title,
                       const std::string& caption, const std::string& originLabel,
                       const std::string& originClass) {
    std::ostringstream out;
    out << "<figure class=\"figure\"><figcaption class=\"figure-title\">"
        << htmlEscape(title) << "</figcaption><div id=\"" << id << "\" class=\"chart\"></div>"
        << "<figcaption class=\"figure-note\">" << htmlEscape(caption)
        << " <span class=\"tag " << originClass << "\">" << htmlEscape(originLabel)
        << "</span></figcaption></figure>";
    return out.str();
}

std::string section(const std::string& id, const std::string& title, const std::string& body) {
    std::ostringstream out;
    out << "<section id=\"" << id << "\" class=\"report-section\"><h2>" << htmlEscape(title)
        << "</h2>" << body << "</section>";
    return out.str();
}
} // namespace

// ---------------------------------------------------------------------------
// ReportGenerator::generate
// ---------------------------------------------------------------------------
Result<ReportPaths> ReportGenerator::generate(const AssessmentResult& result,
                                              const StressDataset& dataset,
                                              const ReportOptions& options) {
    std::error_code ec;
    std::filesystem::create_directories(options.outputDirectory, ec);
    if (ec) {
        return fail<ReportPaths>(ErrorCode::InternalError,
                                 "Could not create report output directory: " + ec.message(),
                                 options.outputDirectory.string());
    }
    const auto& config = result.configuration;
    const auto* primary = result.primary();
    if (primary == nullptr) {
        return fail<ReportPaths>(ErrorCode::InternalError, "Assessment has no primary method");
    }

    auto origin = parseDataOrigin(config.provenance.data_origin);
    const DataOrigin dataOrigin = origin ? origin.value() : DataOrigin::Synthetic;
    const std::string originLabel = provenanceLabel(dataOrigin);
    const std::string originClass = provenanceClass(dataOrigin);

    ReportPaths paths;
    paths.html = options.outputDirectory / "report.html";
    paths.resultsJson = options.outputDirectory / "results.json";
    paths.configurationJson = options.outputDirectory / "configuration.json";
    paths.deterministicAudit = options.outputDirectory / "audit_deterministic.json";
    paths.volatileAudit = options.outputDirectory / "audit_volatile.json";
    paths.plotlyLicense = options.outputDirectory / "PLOTLY_LICENSE.txt";

    auto jsonWrite = writeJsonFile(paths.resultsJson, resultToJson(result));
    if (!jsonWrite) return jsonWrite.error();
    jsonWrite = writeJsonFile(paths.configurationJson, configurationToJson(config));
    if (!jsonWrite) return jsonWrite.error();
    jsonWrite = writeHotSpotHistoryCsv(dataset, result, options.outputDirectory);
    if (!jsonWrite) return jsonWrite.error();
    jsonWrite = writeResultCsvFiles(result, options.outputDirectory);
    if (!jsonWrite) return jsonWrite.error();
    auto audit = AuditLogger::write(result, options.outputDirectory);
    if (!audit) return audit.error();

    std::string plotlyScript;
    {
        std::ifstream stream(options.plotlyScriptPath, std::ios::binary);
        if (!stream) {
            return fail<ReportPaths>(ErrorCode::InternalError,
                                     "Vendored Plotly.js was not found; offline reports cannot "
                                     "be generated without it",
                                     options.plotlyScriptPath.string());
        }
        std::ostringstream buffer;
        buffer << stream.rdbuf();
        plotlyScript = buffer.str();
    }
    if (plotlyScript.find("</script>") != std::string::npos) {
        return fail<ReportPaths>(ErrorCode::InternalError,
                                 "Vendored Plotly.js contains a literal script-closing tag");
    }

    const auto plotlyLicenseSource = options.plotlyScriptPath.parent_path() / "PLOTLY_LICENSE.txt";
    std::error_code licenseEc;
    if (std::filesystem::exists(plotlyLicenseSource, licenseEc) && !licenseEc) {
        std::filesystem::copy_file(plotlyLicenseSource, paths.plotlyLicense,
                                   std::filesystem::copy_options::overwrite_existing, licenseEc);
        if (licenseEc) {
            return fail<ReportPaths>(ErrorCode::InternalError,
                                     "Could not copy Plotly license into report output: " +
                                         licenseEc.message(),
                                     paths.plotlyLicense.string());
        }
    }

    json charts = json::array();
    const auto& pipeline = primary->pipeline;

    {
        json traces = json::array();
        for (const auto& column : dataset.columns()) {
            const auto series = downsample(dataset.time(), column.values_mpa);
            traces.push_back(json{{"x", series.x},
                                  {"y", series.y},
                                  {"type", "scatter"},
                                  {"mode", "lines"},
                                  {"name", "x/t = " + fmt(column.ratio_to_thickness) + " (" +
                                               column.name + ")"}});
        }
        charts.push_back(json{{"id", "chart-surface-history"},
                              {"data", traces},
                              {"layout", layout("Time (s)", "Surface stress (MPa)")}});
    }

    {
        json traces = json::array();
        auto uncorrected = downsample(dataset.time(), pipeline.hot_spot_uncorrected_mpa);
        auto corrected = downsample(dataset.time(), pipeline.hot_spot_corrected_mpa);
        traces.push_back(json{{"x", uncorrected.x}, {"y", uncorrected.y}, {"type", "scatter"},
                              {"mode", "lines"}, {"name", "Uncorrected hot-spot stress"}});
        traces.push_back(json{{"x", corrected.x}, {"y", corrected.y}, {"type", "scatter"},
                              {"mode", "lines"}, {"name", "Corrected hot-spot stress"}});
        charts.push_back(json{{"id", "chart-hotspot-history"},
                              {"data", traces},
                              {"layout", layout("Time (s)", "Hot-spot stress (MPa)")}});
    }

    if (result.methods.size() > 1) {
        json traces = json::array();
        for (const auto& method : result.methods) {
            auto series = downsample(dataset.time(), method.pipeline.hot_spot_corrected_mpa);
            traces.push_back(json{{"x", series.x}, {"y", series.y}, {"type", "scatter"},
                                  {"mode", "lines"},
                                  {"name", method.method == "linear_iiw" ? "IIW linear"
                                                                         : "IIW quadratic"}});
        }
        charts.push_back(json{{"id", "chart-method-comparison"},
                              {"data", traces},
                              {"layout", layout("Time (s)", "Hot-spot stress (MPa)")}});
    }

    {
        auto reversals = extractReversals(pipeline.hot_spot_corrected_mpa);
        if (reversals) {
            std::vector<double> indices;
            indices.reserve(reversals.value().size());
            for (std::size_t i = 0; i < reversals.value().size(); ++i) {
                indices.push_back(static_cast<double>(i));
            }
            const auto series = downsample(indices, reversals.value(), 1500);
            json trace = json{{"x", series.x}, {"y", series.y}, {"type", "scatter"},
                              {"mode", "lines+markers"},
                              {"marker", {{"size", 3}, {"color", "#0f766e"}}},
                              {"name", "Reversals"}};
            charts.push_back(json{{"id", "chart-reversals"},
                                  {"data", json::array({trace})},
                                  {"layout", layout("Reversal index", "Hot-spot stress (MPa)")}});
        }
    }

    {
        json x = json::array();
        json y = json::array();
        for (const auto& bin : pipeline.histogram.bins) {
            x.push_back(bin.range_mpa);
            y.push_back(bin.cycles);
        }
        json trace = json{{"x", x}, {"y", y}, {"type", "bar"},
                          {"marker", {{"color", "#245a7a"}}}, {"name", "Cycle count"}};
        charts.push_back(json{{"id", "chart-rainflow-histogram"},
                              {"data", json::array({trace})},
                              {"layout", layout("Stress range (MPa)", "Cycles (weighted)")}});
    }

    {
        SNCurve curve(config.sn);
        const double maxRange = std::max({pipeline.damage.per_bin.empty()
                                              ? 100.0
                                              : pipeline.damage.per_bin.back().range_mpa,
                                          curve.kneeStressMpa() * 2.0, 10.0});
        const double minRange = std::max(1.0, curve.cutOffStressMpa() * 0.7);
        const int points = 250;
        json caX = json::array(), caY = json::array(), vaX = json::array(), vaY = json::array();
        for (int i = 0; i < points; ++i) {
            const double t = static_cast<double>(i) / (points - 1);
            const double stress = minRange * std::pow(maxRange / minRange, t);
            SNParameters caParameters = config.sn;
            caParameters.convention = FatigueConvention::ConstantAmplitude;
            SNCurve caCurve(caParameters);
            const auto caLife = caCurve.evaluate(stress);
            if (caLife.contributes) {
                caX.push_back(stress);
                caY.push_back(caLife.cycles_to_failure);
            }
            const auto vaLife = curve.evaluate(stress);
            if (vaLife.contributes) {
                vaX.push_back(stress);
                vaY.push_back(vaLife.cycles_to_failure);
            }
        }
        json traces = json::array();
        traces.push_back(json{{"x", caX}, {"y", caY}, {"type", "scatter"}, {"mode", "lines"},
                              {"name", "CA convention"}, {"line", {{"color", "#c58a32"}}}});
        traces.push_back(json{{"x", vaX}, {"y", vaY}, {"type", "scatter"}, {"mode", "lines"},
                              {"name", "VA convention"}, {"line", {{"color", "#245a7a"}}}});
        charts.push_back(json{{"id", "chart-sn-curve"},
                              {"data", traces},
                              {"layout", layout("Stress range (MPa)", "Cycles to failure N",
                                                true, true)}});
    }

    {
        json x = json::array(), y = json::array(), text = json::array();
        SNCurve curve(config.sn);
        for (const auto& bin : pipeline.damage.per_bin) {
            if (!bin.contributes) continue;
            x.push_back(bin.range_mpa);
            y.push_back(bin.fatigue_life);
            text.push_back("cycles = " + fmt(bin.cycles));
        }
        json trace = json{{"x", x}, {"y", y}, {"type", "scatter"}, {"mode", "markers"},
                          {"marker", {{"size", 7}, {"color", "#0f766e"}}},
                          {"text", text}, {"name", "Applied cycle ranges"}};
        charts.push_back(json{{"id", "chart-applied-cycles"},
                              {"data", json::array({trace})},
                              {"layout", layout("Stress range (MPa)", "Fatigue life N", true, true)}});
    }

    {
        json x = json::array(), y = json::array();
        for (const auto& bin : pipeline.damage.per_bin) {
            if (bin.contribution <= 0.0) continue;
            x.push_back(bin.range_mpa);
            y.push_back(bin.contribution);
        }
        json trace = json{{"x", x}, {"y", y}, {"type", "bar"},
                          {"marker", {{"color", "#b3261e"}}}, {"name", "Damage contribution"}};
        charts.push_back(json{{"id", "chart-damage-contributions"},
                              {"data", json::array({trace})},
                              {"layout", layout("Stress range (MPa)",
                                                "Damage contribution n/N", false, true)}});
    }

    for (const auto& robustness : result.robustness) {
        if (!robustness.enabled || robustness.samples.empty()) continue;
        json x = json::array(), y = json::array(), z = json::array(), damage = json::array(),
             labels = json::array();
        const std::size_t axes = robustness.intervals.size();
        for (const auto& sample : robustness.samples) {
            x.push_back(sample.reference_ratios[0]);
            y.push_back(axes > 1 ? sample.reference_ratios[1] : sample.damage);
            z.push_back(axes > 2 ? sample.reference_ratios[2] : sample.damage);
            damage.push_back(sample.damage);
            labels.push_back(sample.nominal ? "nominal" : (sample.corner ? "corner" : "sample"));
        }
        std::string id = "chart-robustness-" + robustness.intervals.size();
        if (axes >= 3) {
            json trace = json{{"x", x}, {"y", y}, {"z", z}, {"type", "scatter3d"},
                              {"mode", "markers"},
                              {"marker", {{"size", 5}, {"color", damage}, {"colorscale", "Viridis"},
                                          {"colorbar", {{"title", "Damage D"}}}}},
                              {"text", labels}, {"name", "Sampled reference distances"}};
            json chartLayout = layout("x1/t", "x2/t", false, false);
            chartLayout["scene"] = json{{"xaxis", {{"title", "x1/t"}}},
                                        {"yaxis", {{"title", "x2/t"}}},
                                        {"zaxis", {{"title", "x3/t"}}}};
            chartLayout["showlegend"] = false;
            charts.push_back(json{{"id", id}, {"data", json::array({trace})},
                                  {"layout", chartLayout}});
        } else {
            json trace = json{{"x", x}, {"y", y}, {"type", "scatter"}, {"mode", "markers"},
                              {"marker", {{"size", 9}, {"color", damage}, {"colorscale", "Viridis"},
                                          {"showscale", true}, {"colorbar", {{"title", "Damage D"}}}}},
                              {"text", labels}, {"name", "Sampled reference distances"}};
            charts.push_back(json{{"id", id}, {"data", json::array({trace})},
                                  {"layout", layout("x1/t", axes > 1 ? "x2/t" : "Damage D")}});
        }
    }

    if (result.methods.size() > 1) {
        json labels = json::array({"Effective hot-spot stress range", "Total Miner damage"});
        json linearValues = json::array({result.comparison().linear_hot_spot_range_mpa,
                                         result.comparison().linear_damage});
        json quadraticValues = json::array({result.comparison().quadratic_hot_spot_range_mpa,
                                            result.comparison().quadratic_damage});
        json traces = json::array();
        traces.push_back(json{{"x", labels}, {"y", linearValues}, {"type", "bar"},
                              {"name", "Linear"}, {"marker", {{"color", "#245a7a"}}}});
        traces.push_back(json{{"x", labels}, {"y", quadraticValues}, {"type", "bar"},
                              {"name", "Quadratic"}, {"marker", {{"color", "#0f766e"}}}});
        json chartLayout = layout("Metric", "Value", false, true);
        chartLayout["barmode"] = "group";
        charts.push_back(json{{"id", "chart-summary-comparison"}, {"data", traces},
                              {"layout", chartLayout}});
    }

    if (options.meshStudy.has_value()) {
        const auto& mesh = options.meshStudy.value();
        json h = json::array(), sigma = json::array(), names = json::array();
        for (const auto& comparison : mesh.comparisons) {
            h.push_back(comparison.characteristic_size_mm);
            sigma.push_back(comparison.hot_spot_stress_mpa);
            names.push_back(comparison.name);
        }
        json trace = json{{"x", h}, {"y", sigma}, {"type", "scatter"}, {"mode", "lines+markers"},
                          {"text", names}, {"name", "Hot-spot stress"}};
        charts.push_back(json{{"id", "chart-mesh-sensitivity"},
                              {"data", json::array({trace})},
                              {"layout", layout("Characteristic mesh size h (mm)",
                                                "Hot-spot stress range (MPa)")}});
        json normalized = json::array();
        if (!sigma.empty()) {
            const double coarse = sigma[0].get<double>();
            for (const auto& value : sigma) {
                normalized.push_back(100.0 * (value.get<double>() - coarse) / coarse);
            }
        }
        json trace2 = json{{"x", h}, {"y", normalized}, {"type", "scatter"},
                           {"mode", "lines+markers"}, {"name", "Relative change vs coarse"}};
        json chartLayout2 = layout("Characteristic mesh size h (mm)",
                                   "Relative change vs coarse (%)");
        charts.push_back(json{{"id", "chart-mesh-convergence"}, {"data", json::array({trace2})},
                              {"layout", chartLayout2}});
    }

    json verificationJson = json::array();
    if (options.verification.has_value()) {
        for (const auto& item : options.verification.value().cases) {
            verificationJson.push_back(json{{"id", item.id},
                                            {"name", item.name},
                                            {"category", item.category},
                                            {"status", BenchmarkRunner::statusName(item.status)},
                                            {"expected", item.expected},
                                            {"actual", item.actual},
                                            {"tolerance", item.tolerance}});
        }
    }

    std::ostringstream html;
    html << "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\">"
         << "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
         << "<title>HSA-UQ Assessment Report - " << htmlEscape(result.assessment_id)
         << "</title><style>" << R"CSS(
:root{--bg:#f4f6f8;--surface:#ffffff;--surface-2:#f8fafc;--surface-3:#eef2f6;--border:#d9e1e8;--border-strong:#c4d0db;--text:#17212f;--text-2:#526174;--text-muted:#5f7084;--primary:#245a7a;--primary-hover:#1d4d69;--selection:#e6f0f7;--teal:#0f766e;--amber:#c58a32;--red:#b3261e;--sidebar:#f7f9fb;--sidebar-text:#314154;--sidebar-muted:#58697c;}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.6 "Segoe UI Variable Text","Segoe UI","Noto Sans",Arial,sans-serif}
.report-shell{display:grid;grid-template-columns:260px minmax(0,1fr);min-height:100vh}
.report-nav{background:var(--sidebar);color:var(--sidebar-text);padding:28px 22px;position:sticky;top:0;height:100vh;overflow:auto;border-right:1px solid var(--border)}
.report-nav .brand{font-weight:700;font-size:22px;letter-spacing:.01em;color:var(--text)}.report-nav .sub{color:var(--sidebar-muted);font-size:12px;margin:6px 0 24px;line-height:1.4}
.report-nav a{display:block;color:var(--sidebar-text);text-decoration:none;padding:8px 10px;font-size:13px;border-radius:6px}
.report-nav a:hover{background:var(--surface-3);color:var(--text)}.report-main{max-width:1240px;width:100%;padding:38px 44px 80px}
.report-header{border-bottom:1px solid var(--border);padding-bottom:20px;margin-bottom:28px}
.report-header h1{font-size:30px;line-height:1.2;margin:0 0 8px;color:var(--text);font-weight:700}.report-header .meta{color:var(--text-2);font-size:13px}
.tag{display:inline-block;border-radius:10px;padding:3px 10px;font-size:11px;font-weight:650;border:1px solid transparent}
.tag.synthetic{background:#fcf1d8;color:#6e470b;border-color:#c58a32}.tag.analytical{background:#e9f2f8;color:#1e4f6c;border-color:#245a7a}.tag.fea{background:#e7f5f2;color:#0a5b55;border-color:#0f766e}.tag.benchmark{background:#efedf8;color:#4e3f86;border-color:#6b5ca5}.tag.experimental{background:#fbe9e8;color:#8e1e17;border-color:#b3261e}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:12px;margin:18px 0}
.card{background:var(--surface);border:1px solid var(--border);border-left:3px solid var(--primary);border-radius:6px;padding:16px 18px}
.card .label{font-size:12px;font-weight:600;color:var(--text-2)}.card .value{font-size:24px;font-weight:700;margin-top:4px;color:var(--text)}.card .unit{font-size:12px;color:var(--text-2)}
.card.critical{border-left-color:var(--red)}.card.ok{border-left-color:var(--teal)}
.report-section{background:var(--surface);border:1px solid var(--border);border-radius:8px;padding:26px 30px;margin:18px 0}
.report-section h2{font-size:20px;font-weight:650;margin:0 0 14px;padding-bottom:10px;border-bottom:1px solid var(--border);color:var(--text)}
.report-section h3{font-size:16px;font-weight:600;margin:22px 0 8px;color:var(--text)}
p{margin:8px 0}table{width:100%;border-collapse:collapse;margin:12px 0;font-size:13px}th,td{border:1px solid var(--border);padding:8px 10px;text-align:left;vertical-align:top}th{background:var(--surface-3);color:var(--text-2);font-weight:600}tbody tr:nth-child(even){background:var(--surface-2)}
.figure{margin:20px 0 26px}.figure-title{font-weight:600;font-size:14px;margin-bottom:6px}.figure-note{font-size:12px;color:var(--text-2);margin-top:6px}.chart{height:390px;border:1px solid var(--border);border-radius:6px;background:var(--surface)}
.note{background:#e9f2f8;border-left:3px solid var(--primary);border-radius:4px;padding:10px 14px;margin:12px 0;font-size:13px;color:var(--text)}
.note.warn{background:#fbf1e2;border-left-color:var(--amber)}.note.critical{background:#fbe9e8;border-left-color:var(--red)}.note.ok{background:#e7f5f2;border-left-color:var(--teal)}
code,pre{font-family:"Cascadia Mono",Consolas,"Courier New",monospace;font-size:12px}pre{background:var(--surface-2);color:var(--text);border:1px solid var(--border);padding:14px;overflow:auto;border-radius:6px}
.pass{color:#0a5b55;font-weight:600}.fail{color:#8e1e17;font-weight:600}.unavailable{color:#7a4a08;font-weight:600}
.small{font-size:12px;color:var(--text-2)}.grid2{display:grid;grid-template-columns:1fr 1fr;gap:18px}
@media (max-width:900px){.report-shell{grid-template-columns:1fr}.report-nav{position:static;height:auto}.report-main{padding:24px}.grid2{grid-template-columns:1fr}}
@media print{.report-nav{display:none}.report-shell{display:block}.report-main{max-width:none;padding:0}.report-section{break-inside:avoid;border:0;padding:12px 0}.chart{height:320px}.report-section h2{break-after:avoid}body{background:#fff}.note{break-inside:avoid}}
)CSS"
         << "</style></head><body><div class=\"report-shell\"><nav class=\"report-nav\">"
         << "<div class=\"brand\">HSA-UQ</div><div class=\"sub\">Hot-Spot Analysis with "
            "Uncertainty Quantification</div>"
         << "<a href=\"#summary\">Executive summary</a><a href=\"#provenance\">Provenance</a>"
         << "<a href=\"#configuration\">Configuration</a><a href=\"#methodology\">Methodology</a>"
         << "<a href=\"#extrapolation\">Extrapolation</a><a href=\"#rainflow\">Rainflow</a>"
         << "<a href=\"#sn\">S-N evaluation</a><a href=\"#damage\">Miner damage</a>"
         << "<a href=\"#robustness\">Robustness</a>";
    if (options.meshStudy.has_value()) html << "<a href=\"#mesh\">Mesh study</a>";
    html << "<a href=\"#verification\">Verification</a><a href=\"#reproduction\">Reproduction</a>"
         << "<a href=\"#limitations\">Limitations</a></nav><main class=\"report-main\">";

    html << "<header class=\"report-header\"><div class=\"tag " << originClass << "\">"
         << htmlEscape(originLabel) << "</div><h1>Structural Hot-Spot Fatigue Assessment</h1>"
         << "<div class=\"meta\">" << htmlEscape(config.project_name) << " &middot; Assessment "
         << htmlEscape(result.assessment_id) << " &middot; Schema " << htmlEscape(config.schema_version)
         << " &middot; HSA-UQ " << htmlEscape(kApplicationVersion) << "</div></header>";

    {
        const auto& damage = pipeline.damage;
        std::ostringstream body;
        body << "<div class=\"cards\">"
             << "<div class=\"card\"><div class=\"label\">Effective hot-spot stress range</div>"
             << "<div class=\"value\">" << fmt(pipeline.hot_spot_range_corrected_mpa, 5)
             << " <span class=\"unit\">MPa</span></div></div>"
             << "<div class=\"card\"><div class=\"label\">Rainflow cycles</div><div class=\"value\">"
             << fmt(pipeline.histogram.total_cycles, 4) << "</div></div>"
             << "<div class=\"card\"><div class=\"label\">Miner damage D</div><div class=\"value\">"
             << fmtScientific(damage.total_damage, 4) << "</div></div>"
             << "<div class=\"card " << (damage.critical ? "critical" : "ok")
             << "\"><div class=\"label\">Criticality (D >= 1)</div><div class=\"value\">"
             << (damage.critical ? "Flagged" : "Not flagged") << "</div></div>"
             << "<div class=\"card\"><div class=\"label\">Convention</div><div class=\"value\">"
             << toString(config.sn.convention) << "</div></div></div>";
        body << "<p>This assessment applies the IIW type &ldquo;a&rdquo; structural hot-spot "
                "procedure to the supplied surface-stress history of <strong>"
             << result.sample_count << "</strong> samples. The selected method is <strong>"
             << htmlEscape(primary->method) << "</strong> with the "
             << toString(config.sn.convention) << " S-N convention. The thickness factor is "
             << fmt(pipeline.thickness_factor, 8) << " (plate thickness "
             << fmt(config.geometry.plate_thickness_mm, 4) << " mm, reference thickness "
             << fmt(config.thickness_correction.t_ref_mm, 4) << " mm).</p>";
        if (result.methods.size() > 1) {
            const auto comparison = result.comparison();
            body << "<div class=\"note\"><strong>Methodological sensitivity.</strong> The linear "
                    "and quadratic extrapolations differ by "
                 << fmt(comparison.sigma_difference_mpa, 5) << " MPa in hot-spot stress range ("
                 << fmt(comparison.sigma_relative_difference_percent, 4)
                 << "%) and by " << fmtScientific(comparison.damage_difference, 4)
                 << " in damage (" << fmt(comparison.damage_relative_difference_percent, 4)
                 << "%). This difference is methodological sensitivity, not a numerical error.</div>";
        }
        body << "<div class=\"note " << (damage.critical ? "critical" : "ok") << "\">"
             << (damage.critical ? "Miner damage is at or above the conventional D = 1 design index."
                                 : "Miner damage is below the conventional D = 1 design index.")
             << " D = 1 is a codified design index, not a universal physical failure threshold.</div>";
        html << section("summary", "Executive summary", body.str());
    }

    {
        std::ostringstream body;
        std::vector<std::vector<std::string>> rows{
            {"Data origin", "<span class=\"tag " + originClass + "\">" + htmlEscape(originLabel) +
                                "</span>"},
            {"Solver identification", htmlEscape(config.provenance.solver)},
            {"Solver version", htmlEscape(config.provenance.solver_version)},
            {"Stress recovery", htmlEscape(config.provenance.stress_recovery)},
            {"Source description", htmlEscape(config.provenance.source_description)},
            {"Git SHA", "<code>" + htmlEscape(config.provenance.git_sha) + "</code>"},
            {"Dataset file", "<code>" + htmlEscape(result.dataset_path) + "</code>"},
            {"Dataset SHA-256", "<code>" + htmlEscape(result.dataset_sha256) + "</code>"},
            {"Configuration SHA-256",
             "<code>" + htmlEscape(result.configuration_sha256) + "</code>"},
            {"Configuration file", "<code>" + htmlEscape(result.configuration_path) + "</code>"},
            {"Samples", std::to_string(result.sample_count)},
            {"Input representation", toString(config.stress_history.representation)}};
        body << table(rows, {"Field", "Value"});
        body << "<div class=\"note warn\">Data are labelled by provenance. Synthetic "
                "demonstration data are not finite-element results and are not experimental "
                "evidence.</div>";
        html << section("provenance", "Dataset provenance", body.str());
    }

    {
        std::ostringstream body;
        std::vector<std::vector<std::string>> rows;
        rows.push_back({"Plate thickness", fmt(config.geometry.plate_thickness_mm) + " mm"});
        rows.push_back({"Hot-spot type", htmlEscape(config.geometry.hot_spot_type)});
        rows.push_back({"Joint family", htmlEscape(config.geometry.joint_family)});
        rows.push_back({"Young's modulus", fmt(config.material.youngs_modulus_gpa) + " GPa"});
        rows.push_back({"Poisson's ratio", fmt(config.material.poisson_ratio)});
        rows.push_back({"Extrapolation method", htmlEscape(config.extrapolation.method)});
        rows.push_back({"Rainflow convention",
                        htmlEscape(config.extrapolation.rainflow_convention)});
        rows.push_back({"Fatigue class FAT", fmt(config.sn.fatigue_class_mpa) + " MPa"});
        rows.push_back({"m1 / m2", fmt(config.sn.m1) + " / " + fmt(config.sn.m2)});
        rows.push_back({"N_C / N_knee / N_cut",
                        fmtScientific(config.sn.n_c) + " / " + fmtScientific(config.sn.n_knee) +
                            " / " + fmtScientific(config.sn.n_cut)});
        rows.push_back({"CA/VA convention", toString(config.sn.convention)});
        rows.push_back({"Thickness correction",
                        "t_ref = " + fmt(config.thickness_correction.t_ref_mm) +
                            " mm, n_t = " + fmt(config.thickness_correction.n_t)});
        body << table(rows, {"Parameter", "Value"});
        html << section("configuration", "Geometry, material and configuration", body.str());
    }

    {
        std::ostringstream body;
        body << "<p>The computational sequence is: (1) read the spatially resolved surface-stress "
                "history; (2) form the structural hot-spot stress history by applying the "
                "extrapolation weights to every time sample; (3) apply the IIW thickness "
                "correction after extrapolation and before S-N evaluation; (4) extract reversals "
                "and count cycles; (5) evaluate the IIW S-N curve; (6) accumulate Palmgren-Miner "
                "damage.</p>";
        body << "<p>Rainflow counting is not applied separately at each reference point, and "
                "cycle histograms are not extrapolated. This order is required because rainflow "
                "extraction is not a linear operator.</p>";
        body << "<div class=\"note\"><strong>Counting convention.</strong> The primary convention "
                "is the four-point scan specified in the thesis (Chapter 5 and Appendix A): a "
                "cycle is extracted when the middle range is no greater than either adjacent "
                "range; counted reversals are removed and the scan restarts. Residual reversals "
                "are retained as half-cycles with weight 0.5. The thesis labels this procedure "
                "as an ASTM E1049 four-point algorithm; HSA-UQ records it as <code>"
             << htmlEscape(config.extrapolation.rainflow_convention)
             << "</code> and does not claim equivalence with every implementation labelled ASTM "
                "E1049 or Amzallag four-point without an executed comparison.</div>";
        html << section("methodology", "Methodology and computational order", body.str());
    }

    {
        std::ostringstream body;
        std::vector<std::vector<std::string>> rows;
        for (std::size_t i = 0; i < pipeline.weights.ratios.size(); ++i) {
            rows.push_back({fmt(pipeline.weights.ratios[i]),
                            fmt(pipeline.weights.weights[i], 17),
                            i < pipeline.weights.exact_rational.size()
                                ? "<code>" + htmlEscape(pipeline.weights.exact_rational[i]) + "</code>"
                                : "computed",
                            i < pipeline.weights.normative_display.size()
                                ? fmt(pipeline.weights.normative_display[i])
                                : "n/a"});
        }
        rows.push_back({"Sum", fmt(pipeline.weights.sum(), 17), "—", "—"});
        body << table(rows, {"x/t", "Computational weight", "Exact rational", "Rounded display"});
        body << "<p>The computational coefficients are the exact rational weights. Rounded IIW "
                "values are displayed for context only and are never used in the calculation.</p>";
        body << "<div class=\"grid2\"><div>" << table(
            {{"Max hot-spot (uncorrected)", fmt(pipeline.max_hot_spot_uncorrected_mpa) + " MPa"},
             {"Min hot-spot (uncorrected)", fmt(pipeline.min_hot_spot_uncorrected_mpa) + " MPa"},
             {"Range (uncorrected)", fmt(pipeline.hot_spot_range_uncorrected_mpa) + " MPa"},
             {"Range (corrected)", fmt(pipeline.hot_spot_range_corrected_mpa) + " MPa"}},
            {"Quantity", "Value"}) << "</div><div>" << table(
            {{"Thickness factor", fmt(pipeline.thickness_factor, 10)},
             {"Time at maximum", fmt(pipeline.time_at_max_hot_spot_s) + " s"},
             {"Time at minimum", fmt(pipeline.time_at_min_hot_spot_s) + " s"},
             {"Reference points", std::to_string(pipeline.reference_ratios.size())}},
            {"Quantity", "Value"}) << "</div></div>";
        json refRows = json::array();
        std::vector<std::vector<std::string>> refTable;
        for (std::size_t i = 0; i < pipeline.reference_ratios.size(); ++i) {
            refTable.push_back({fmt(pipeline.reference_ratios[i]),
                                fmt(pipeline.reference_stress_at_max_mpa[i]),
                                fmt(pipeline.reference_stress_at_min_mpa[i])});
        }
        body << table(refTable, {"x/t", "Stress at max hot-spot (MPa)",
                                 "Stress at min hot-spot (MPa)"});
        html << section("extrapolation", "Extrapolation", body.str());
        html << chartBlock("chart-surface-history", "Surface stress histories at reference locations",
                           "Every available reference-point history from the input CSV.",
                           originLabel, originClass);
        html << chartBlock("chart-hotspot-history", "Extrapolated hot-spot stress history",
                           "The extrapolation is applied to every time sample.", originLabel,
                           originClass);
        if (result.methods.size() > 1) {
            html << chartBlock("chart-method-comparison", "Linear versus quadratic extrapolation",
                               "Methodological comparison on the same input history.", originLabel,
                               originClass);
        }
    }

    {
        std::ostringstream body;
        std::vector<std::vector<std::string>> rows{
            {"Convention", htmlEscape(toString(pipeline.histogram.convention))},
            {"Reversals", std::to_string(pipeline.histogram.reversal_count)},
            {"Full cycles", std::to_string(pipeline.histogram.full_cycle_count)},
            {"Half-cycles", std::to_string(pipeline.histogram.half_cycle_count)},
            {"Total weighted cycles", fmt(pipeline.histogram.total_cycles, 8)},
            {"Largest recorded range", fmt(pipeline.histogram.residual_range_mpa) + " MPa"}};
        body << table(rows, {"Quantity", "Value"});
        std::vector<std::vector<std::string>> bins;
        std::size_t shown = 0;
        for (const auto& bin : pipeline.histogram.bins) {
            if (shown++ >= 80) break;
            bins.push_back({fmt(bin.range_mpa), fmt(bin.mean_mpa), fmt(bin.cycles),
                            std::to_string(bin.full_cycles), std::to_string(bin.half_cycles)});
        }
        body << table(bins, {"Range (MPa)", "Mean (MPa)", "Weighted cycles", "Full", "Half"});
        if (pipeline.histogram.bins.size() > 80) {
            body << "<p class=\"small\">Showing the first 80 bins. The complete histogram is "
                    "provided in the CSV and JSON outputs.</p>";
        }
        html << section("rainflow", "Rainflow cycle counting", body.str());
        html << chartBlock("chart-reversals", "Reversal points of the hot-spot stress history",
                           "Turning points extracted before cycle counting.", originLabel,
                           originClass);
        html << chartBlock("chart-rainflow-histogram", "Rainflow cycle histogram",
                           "Weighted cycle counts per stress-range bin.", originLabel, originClass);
    }

    {
        std::ostringstream body;
        SNCurve curve(config.sn);
        std::vector<std::vector<std::string>> rows{
            {"C1", fmtScientific(curve.c1())}, {"C2", fmtScientific(curve.c2())},
            {"Knee stress ΔσD", fmt(curve.kneeStressMpa()) + " MPa"},
            {"Cut-off stress ΔσL", fmt(curve.cutOffStressMpa()) + " MPa"},
            {"N(ΔσD)", fmtScientific(curve.evaluate(curve.kneeStressMpa()).cycles_to_failure)},
            {"N(ΔσL)", fmtScientific(curve.evaluate(curve.cutOffStressMpa()).cycles_to_failure)}};
        body << table(rows, {"Parameter", "Value"});
        body << "<p>" << (config.sn.convention == FatigueConvention::ConstantAmplitude
                              ? "CA convention: the primary branch is used above the "
                                "constant-amplitude fatigue limit; ranges below the limit "
                                "contribute zero damage."
                              : "VA convention: the primary branch is used above the knee "
                                "stress, the secondary branch between the cut-off and knee, and "
                                "ranges below the cut-off contribute zero damage.")
             << "</p>";
        html << section("sn", "S-N curve evaluation", body.str());
        html << chartBlock("chart-sn-curve", "IIW FAT-class S-N curve",
                           "CA and VA branches on logarithmic axes. Both are shown for "
                           "traceability; only the configured convention is used for damage.",
                           originLabel, originClass);
        html << chartBlock("chart-applied-cycles", "Applied cycle ranges on the S-N plane",
                           "Each point is a contributing rainflow bin.", originLabel, originClass);
    }

    {
        std::ostringstream body;
        const auto& damage = pipeline.damage;
        body << "<div class=\"cards\"><div class=\"card " << (damage.critical ? "critical" : "ok")
             << "\"><div class=\"label\">Total damage D</div><div class=\"value\">"
             << fmtScientific(damage.total_damage, 8) << "</div></div>"
             << "<div class=\"card\"><div class=\"label\">Total cycles</div><div class=\"value\">"
             << fmt(damage.total_cycles, 6) << "</div></div>"
             << "<div class=\"card\"><div class=\"label\">Cycles below cut-off</div>"
             << "<div class=\"value\">" << fmt(damage.cycles_below_cutoff, 6)
             << "</div></div></div>";
        std::vector<std::vector<std::string>> rows;
        std::size_t shown = 0;
        for (const auto& bin : damage.per_bin) {
            if (shown++ >= 80) break;
            rows.push_back({fmt(bin.range_mpa), fmt(bin.mean_mpa), fmt(bin.cycles),
                            fmtScientific(bin.fatigue_life), fmtScientific(bin.contribution),
                            htmlEscape(bin.branch)});
        }
        body << table(rows, {"Range (MPa)", "Mean (MPa)", "Cycles", "Life N", "n/N", "Branch"});
        html << section("damage", "Palmgren-Miner damage", body.str());
        html << chartBlock("chart-damage-contributions", "Individual damage contributions",
                           "Per-bin n/N contributions on a logarithmic damage axis.", originLabel,
                           originClass);
        if (result.methods.size() > 1) {
            html << chartBlock("chart-summary-comparison", "Method summary comparison",
                               "Hot-spot stress range and total damage for linear and quadratic "
                               "methods. The axes use a logarithmic scale; compare bars only "
                               "within the same group.",
                               originLabel, originClass);
        }
    }

    {
        std::ostringstream body;
        if (result.robustness.empty()) {
            body << "<p>No robustness study was executed for this assessment.</p>";
        } else {
            body << "<p>The robustness study perturbs the reference distances over configured "
                    "intervals. Corner evaluations bound the extrapolation for fixed stress "
                    "data; the full pipeline is also evaluated at sampled distance "
                    "combinations.</p>";
            body << "<div class=\"note warn\"><strong>Interpretation.</strong> The sampled "
                    "damage range is a deterministic sensitivity range. It is not a rigorous "
                    "interval bound on rainflow counting or damage, and it is not a physical "
                    "uncertainty interval.</div>";
            for (const auto& robustness : result.robustness) {
                body << "<h3>" << htmlEscape(robustness.nominal.reference_ratios.empty()
                                                 ? "Robustness study"
                                                 : "Study " +
                                                       fmt(robustness.nominal.reference_ratios[0]))
                     << "</h3>";
                std::vector<std::vector<std::string>> rows{
                    {"Nominal hot-spot range", fmt(robustness.nominal.hot_spot_range_mpa) + " MPa"},
                    {"Nominal damage", fmtScientific(robustness.nominal.damage)},
                    {"Sampled damage range",
                     fmtScientific(robustness.sampled_damage_min) + " to " +
                         fmtScientific(robustness.sampled_damage_max)},
                    {"Corner damage range",
                     fmtScientific(robustness.corner_damage_min) + " to " +
                         fmtScientific(robustness.corner_damage_max)},
                    {"Sampled stress-range range",
                     fmt(robustness.sampled_stress_range_min) + " to " +
                         fmt(robustness.sampled_stress_range_max) + " MPa"},
                    {"Stress containment", robustness.stress_containment_ok ? "PASS" : "FAIL"},
                    {"Nominal inside sampled damage",
                     robustness.nominal_inside_sampled_damage ? "PASS" : "FAIL"},
                    {"Max containment violation",
                     fmt(robustness.max_stress_containment_violation_mpa) + " MPa"}};
                body << table(rows, {"Quantity", "Value"});
                std::vector<std::vector<std::string>> samples;
                std::size_t shown = 0;
                for (const auto& sample : robustness.samples) {
                    if (shown++ >= 100) break;
                    std::string ratios;
                    for (double ratio : sample.reference_ratios) {
                        if (!ratios.empty()) ratios += ", ";
                        ratios += fmt(ratio);
                    }
                    samples.push_back({ratios, sample.nominal ? "yes" : "no",
                                       sample.corner ? "yes" : "no",
                                       fmt(sample.hot_spot_range_mpa),
                                       fmtScientific(sample.damage)});
                }
                body << table(samples, {"Reference distances x/t", "Nominal", "Corner",
                                        "Hot-spot range (MPa)", "Damage"});
                for (const auto& warning : robustness.warnings) {
                    body << "<div class=\"note warn\">" << htmlEscape(warning) << "</div>";
                }
            }
        }
        html << section("robustness", "Reference-distance robustness", body.str());
        for (const auto& robustness : result.robustness) {
            if (robustness.enabled) {
                html << chartBlock("chart-robustness-" +
                                       std::to_string(robustness.intervals.size()),
                                   "Reference-distance robustness samples",
                                   "Each marker is a full-pipeline assessment at a sampled "
                                   "reference-distance combination.",
                                   originLabel, originClass);
                break;
            }
        }
    }

    if (options.meshStudy.has_value()) {
        const auto& mesh = options.meshStudy.value();
        std::ostringstream body;
        body << "<p>" << htmlEscape(mesh.data.title) << "</p>";
        body << "<div class=\"note " << (mesh.data.feaExecuted ? "ok" : "warn") << "\">"
             << (mesh.data.feaExecuted
                     ? "The mesh study records an executed finite-element run. Solver: " +
                           htmlEscape(mesh.data.solver) + " " + htmlEscape(mesh.data.solverVersion)
                     : "This mesh study is synthetic/analytical and does not represent an "
                       "executed finite-element analysis.")
             << "</div>";
        std::vector<std::vector<std::string>> rows;
        for (const auto& comparison : mesh.comparisons) {
            rows.push_back({htmlEscape(comparison.name), fmt(comparison.characteristic_size_mm),
                            fmt(comparison.hot_spot_stress_mpa),
                            fmt(comparison.relative_to_coarse_percent),
                            fmt(comparison.relative_to_previous_percent),
                            comparison.monotonic_step ? "yes" : "no"});
        }
        body << table(rows, {"Mesh", "h (mm)", "Hot-spot range (MPa)", "vs coarse (%)",
                             "vs previous (%)", "Monotone step"});
        std::vector<std::vector<std::string>> gciRows{
            {"Available", mesh.gci.available ? "yes" : "no"},
            {"Reason", htmlEscape(mesh.gci.reason)},
            {"Refinement ratio", fmt(mesh.gci.refinement_ratio)},
            {"Apparent order p", fmt(mesh.gci.apparent_order)},
            {"GCI fine (%)", fmt(mesh.gci.gci_fine_percent)},
            {"GCI medium (%)", fmt(mesh.gci.gci_medium_percent)},
            {"Extrapolated value (MPa)", fmt(mesh.gci.extrapolated_value_mpa)},
            {"Safety factor", htmlEscape(mesh.gci.safety_factor_note)}};
        body << table(gciRows, {"GCI item", "Value"});
        body << "<div class=\"note warn\">GCI characterises observed numerical convergence of "
                "the selected stress metric. It is not proof of physical accuracy.</div>";
        for (const auto& note : mesh.notes) {
            body << "<div class=\"note\">" << htmlEscape(note) << "</div>";
        }
        html << section("mesh", "Mesh sensitivity and grid convergence", body.str());
        html << chartBlock("chart-mesh-sensitivity", "Mesh sensitivity",
                           "Hot-spot stress versus characteristic mesh size. Provenance: " +
                               provenanceLabel(mesh.data.origin) + ".",
                           provenanceLabel(mesh.data.origin), provenanceClass(mesh.data.origin));
        html << chartBlock("chart-mesh-convergence", "Mesh convergence",
                           "Relative change from the coarsest mesh. Non-monotonic behaviour is "
                           "reported, not smoothed.",
                           provenanceLabel(mesh.data.origin), provenanceClass(mesh.data.origin));
    }

    {
        std::ostringstream body;
        if (options.verification.has_value()) {
            const auto& verification = options.verification.value();
            body << "<div class=\"cards\"><div class=\"card "
                 << (verification.failed == 0 ? "ok" : "critical")
                 << "\"><div class=\"label\">Core checks passed</div><div class=\"value\">"
                 << verification.passed << " / " << verification.cases.size()
                 << "</div></div><div class=\"card "
                 << (verification.failed == 0 ? "ok" : "critical")
                 << "\"><div class=\"label\">Failed</div><div class=\"value\">"
                 << verification.failed << "</div></div></div>";
            std::vector<std::vector<std::string>> rows;
            for (const auto& item : verification.cases) {
                const std::string status = BenchmarkRunner::statusName(item.status);
                std::string cls = "unavailable";
                if (item.status == VerificationStatus::Passed) cls = "pass";
                if (item.status == VerificationStatus::Failed) cls = "fail";
                rows.push_back({htmlEscape(item.id), htmlEscape(item.name),
                                "<span class=\"" + cls + "\">" + status + "</span>",
                                htmlEscape(item.expected), htmlEscape(item.actual)});
            }
            body << table(rows, {"ID", "Case", "Status", "Expected", "Actual"});
        } else {
            body << "<p>No verification snapshot was included with this report. The executable "
                    "core verification suite is run with <code>hsa-uq-tests</code> or from the "
                    "Benchmark Centre in the desktop application. Independent py_fatigue "
                    "comparison is optional and is only reported when actually executed.</p>";
        }
        body << "<div class=\"note\">Verification establishes algorithmic correctness. It does "
                "not establish physical predictive accuracy. No experimental fatigue validation "
                "is included.</div>";
        html << section("verification", "Verification and benchmark status", body.str());
    }

    {
        std::ostringstream body;
        body << "<p>This report is generated from an actual assessment result. The deterministic "
                "audit log contains the configuration, exact weights, histogram, damage "
                "contributions and input hashes. The volatile audit log contains environment "
                "metadata and is not reproducible.</p>";
        body << "<pre>hsa-uq-cli run \"" << htmlEscape(result.configuration_path)
             << "\" --out \"" << htmlEscape(options.outputDirectory.string()) << "\"</pre>";
        body << "<table><tr><th>Software</th><td>HSA-UQ " << htmlEscape(kApplicationVersion)
             << " (" << htmlEscape(kBuildStandard) << ")</td></tr><tr><th>Compiler</th><td>"
             << htmlEscape(result.compiler) << "</td></tr><tr><th>Build type</th><td>"
             << htmlEscape(result.build_type) << "</td></tr><tr><th>Generated (UTC)</th><td>"
             << htmlEscape(AuditLogger::volatileRecord(result).value("timestamp_utc", ""))
             << "</td></tr></table>";
        body << "<p>Print this page to PDF using the browser print dialog. The print stylesheet "
                "removes navigation and preserves sections and figures.</p>";
        html << section("reproduction", "Software, hashes and reproduction", body.str());
    }

    {
        std::ostringstream body;
        body << "<ul><li>This software implements IIW type &ldquo;a&rdquo; structural hot-spot "
                "assessment for welded plate joints only. It is not a general-purpose finite-"
                "element solver or fatigue package.</li>"
             << "<li>Weld-root assessment, effective notch stress, multiaxial critical-plane "
                "fatigue, proprietary FEA result import and universal structural-code support are "
                "out of scope.</li>"
             << "<li>The robustness study is a deterministic sensitivity study, not a "
                "probabilistic uncertainty propagation. No physical uncertainty model is "
                "implemented.</li>"
             << "<li>Sampled damage bounds are not rigorous interval bounds through the "
                "non-smooth rainflow operator.</li>"
             << "<li>No experimental fatigue-life validation is included. Verification provides "
                "algorithmic evidence only.</li>"
             << "<li>D = 1 is a codified design index, not a universal physical failure "
                "threshold.</li>"
             << "<li>Cross-platform bit-for-bit identity of floating-point results is not "
                "claimed. Numerical equivalence must be checked within stated tolerances.</li>"
             << "<li>This is a research artefact and must not be the sole basis for a "
                "safety-critical design decision.</li></ul>";
        html << section("limitations", "Limitations and exclusions", body.str());
    }

    html << "<footer class=\"small\" style=\"margin-top:30px;border-top:1px solid #d8e0e8;"
            "padding-top:14px\">HSA-UQ &middot; " << htmlEscape(kApplicationVersion)
         << " &middot; Report generated from assessment " << htmlEscape(result.assessment_id)
         << ". This document is a research artefact, not a certified design package.</footer>"
         << "</main></div>";

    html << "<script>" << plotlyScript << "</script>";
    html << "<script>const HSA_CHARTS=" << charts.dump() << ";"
         << "const HSA_VERIFICATION=" << verificationJson.dump() << ";"
         << "for(const c of HSA_CHARTS){Plotly.newPlot(c.id,c.data,c.layout,{responsive:true,"
            "displaylogo:false,modeBarButtonsToRemove:['lasso2d','select2d']});}"
         << "window.addEventListener('resize',()=>{for(const c of HSA_CHARTS){"
            "Plotly.Plots.resize(document.getElementById(c.id));}});</script>";
    html << "</body></html>";

    {
        std::ofstream stream(paths.html, std::ios::binary);
        if (!stream) {
            return fail<ReportPaths>(ErrorCode::InternalError, "Could not write HTML report",
                                     paths.html.string());
        }
        stream << html.str();
        if (!stream) {
            return fail<ReportPaths>(ErrorCode::InternalError, "Failed while writing HTML report");
        }
    }

    return ok(std::move(paths));
}

} // namespace hsa
