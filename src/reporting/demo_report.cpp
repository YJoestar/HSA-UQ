#include "hsa/demo.hpp"

#include "hsa/sn_curve.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace hsa {
namespace {

using json = nlohmann::json;

constexpr const char* kBanner =
    "SYNTHETIC ANALYTICAL DEMONSTRATION - NOT FEA OR EXPERIMENTAL DATA";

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

std::string pathText(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return std::string(reinterpret_cast<const char*>(text.data()), text.size());
}

std::string scenarioColor(DemoScenario scenario) {
    switch (scenario) {
    case DemoScenario::LinearVA: return "#245a7a";
    case DemoScenario::QuadraticVA: return "#0f766e";
    case DemoScenario::LinearCA: return "#c58a32";
    case DemoScenario::QuadraticCA: return "#8e4a8e";
    }
    return "#245a7a";
}

json downsample(const std::vector<double>& x, const std::vector<double>& y,
                std::size_t maximum = 3000) {
    json outX = json::array();
    json outY = json::array();
    if (x.empty() || y.empty()) return json{{"x", outX}, {"y", outY}};
    const std::size_t count = std::min(x.size(), y.size());
    const std::size_t stride = std::max<std::size_t>(1, count / maximum);
    for (std::size_t i = 0; i < count; i += stride) {
        outX.push_back(x[i]);
        outY.push_back(y[i]);
    }
    if ((count - 1) % stride != 0) {
        outX.push_back(x[count - 1]);
        outY.push_back(y[count - 1]);
    }
    return json{{"x", outX}, {"y", outY}};
}

json layout(const std::string& xTitle, const std::string& yTitle, bool xLog = false,
            bool yLog = false) {
    json axis = {{"title", xTitle}, {"gridcolor", "#e4ebf1"}, {"zerolinecolor", "#c4d0db"}};
    if (xLog) axis["type"] = "log";
    json yaxis = {{"title", yTitle}, {"gridcolor", "#e4ebf1"}, {"zerolinecolor", "#c4d0db"}};
    if (yLog) yaxis["type"] = "log";
    return json{{"xaxis", axis},
                {"yaxis", yaxis},
                {"margin", {{"l", 70}, {"r", 24}, {"t", 32}, {"b", 58}}},
                {"paper_bgcolor", "#ffffff"},
                {"plot_bgcolor", "#ffffff"},
                {"font", {{"family", "Segoe UI Variable Text, Segoe UI, Arial, sans-serif"},
                          {"size", 12},
                          {"color", "#526174"}}},
                {"hovermode", "closest"},
                {"showlegend", true},
                {"legend", {{"orientation", "h"}, {"y", 1.1}}}};
}

json verticalShape(double x, const std::string& label, const std::string& color) {
    return json{{"type", "line"},
                {"xref", "x"},
                {"yref", "paper"},
                {"x0", x},
                {"x1", x},
                {"y0", 0.0},
                {"y1", 1.0},
                {"line", {{"color", color}, {"width", 1.4}, {"dash", "dot"}}},
                {"label", {{"text", label}, {"textangle", -90}, {"font", {{"size", 10}}}}}};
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

std::string chart(const std::string& id, const std::string& title, const std::string& caption) {
    std::ostringstream out;
    out << "<figure class=\"figure\"><figcaption class=\"figure-title\">"
        << htmlEscape(title) << "</figcaption><div id=\"" << id << "\" class=\"chart\"></div>"
        << "<figcaption class=\"figure-note\">" << htmlEscape(caption) << "</figcaption></figure>";
    return out.str();
}

std::string section(const std::string& id, const std::string& title, const std::string& body) {
    std::ostringstream out;
    out << "<section id=\"" << id << "\" class=\"report-section\"><h2>" << htmlEscape(title)
        << "</h2>" << body << "</section>";
    return out.str();
}

std::string card(const std::string& label, const std::string& value, const std::string& unit,
                 const std::string& accent = {}) {
    std::ostringstream out;
    out << "<div class=\"card" << (accent.empty() ? "" : " " + accent) << "\">"
        << "<div class=\"label\">" << htmlEscape(label) << "</div><div class=\"value\">"
        << htmlEscape(value) << (unit.empty() ? "" : " <span class=\"unit\">" + htmlEscape(unit) +
                                                          "</span>")
        << "</div></div>";
    return out.str();
}

double regionCycles(const CycleHistogram& histogram, double lower, double upper) {
    double total = 0.0;
    for (const auto& bin : histogram.bins) {
        const bool aboveLower = bin.range_mpa >= lower - 1e-9;
        const bool belowUpper = upper < 0.0 || bin.range_mpa < upper - 1e-9;
        if (aboveLower && belowUpper) total += bin.cycles;
    }
    return total;
}

double lagrangeEvaluate(const std::vector<double>& xs, const std::vector<double>& ys,
                        double x) {
    double sum = 0.0;
    for (std::size_t i = 0; i < xs.size() && i < ys.size(); ++i) {
        double term = ys[i];
        for (std::size_t j = 0; j < xs.size() && j < ys.size(); ++j) {
            if (i == j) continue;
            term *= (x - xs[j]) / (xs[i] - xs[j]);
        }
        sum += term;
    }
    return sum;
}

json jsonSafe(const json& value) {
    std::string dumped = value.dump();
    std::string replaced;
    replaced.reserve(dumped.size());
    for (std::size_t i = 0; i < dumped.size(); ++i) {
        if (dumped[i] == '<' && i + 1 < dumped.size() && dumped[i + 1] == '/') {
            replaced += "<\\/";
            ++i;
        } else {
            replaced += dumped[i];
        }
    }
    return json::parse(replaced);
}

const DemoScenarioResult* firstWithMethod(const DemoResult& demo, bool linear) {
    for (const auto& scenario : demo.scenarios) {
        const bool isLinear = scenario.scenario == DemoScenario::LinearVA ||
                              scenario.scenario == DemoScenario::LinearCA;
        if (isLinear == linear) return &scenario;
    }
    return nullptr;
}

} // namespace

Result<std::filesystem::path> generateClassroomDemoReport(
    const DemoResult& demo, const std::filesystem::path& plotlyScriptPath,
    const std::filesystem::path& outputPath) {
    if (demo.scenarios.empty()) {
        return fail<std::filesystem::path>(ErrorCode::InternalError,
                                           "Classroom demonstration has no scenario results");
    }

    std::string plotlyScript;
    {
        std::ifstream stream(plotlyScriptPath, std::ios::binary);
        if (!stream) {
            return fail<std::filesystem::path>(
                ErrorCode::InternalError,
                "Vendored Plotly.js was not found; the offline demonstration report cannot be "
                "generated without it",
                pathText(plotlyScriptPath));
        }
        std::ostringstream buffer;
        buffer << stream.rdbuf();
        plotlyScript = buffer.str();
    }
    if (plotlyScript.empty()) {
        return fail<std::filesystem::path>(ErrorCode::InternalError,
                                           "Vendored Plotly.js is empty",
                                           pathText(plotlyScriptPath));
    }
    if (plotlyScript.find("</script>") != std::string::npos) {
        return fail<std::filesystem::path>(
            ErrorCode::InternalError,
            "Vendored Plotly.js contains a literal script-closing tag");
    }

    std::error_code ec;
    const auto parent = outputPath.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            return fail<std::filesystem::path>(ErrorCode::InternalError,
                                               "Could not create the demonstration report folder",
                                               pathText(parent) + ": " + ec.message());
        }
    }

    const auto licenseSource = plotlyScriptPath.parent_path() / "PLOTLY_LICENSE.txt";
    if (std::filesystem::exists(licenseSource)) {
        std::filesystem::copy_file(licenseSource, parent / "PLOTLY_LICENSE.txt",
                                   std::filesystem::copy_options::overwrite_existing, ec);
    }

    json charts = json::array();

    // ------------------------------------------------------------------
    // Surface stress histories
    // ------------------------------------------------------------------
    {
        json traces = json::array();
        for (const auto& column : demo.dataset.columns()) {
            const auto series = downsample(demo.dataset.time(), column.values_mpa);
            traces.push_back(json{{"x", series["x"]},
                                  {"y", series["y"]},
                                  {"type", "scatter"},
                                  {"mode", "lines"},
                                  {"name", "x/t = " + fmt(column.ratio_to_thickness, 2) + " (" +
                                               column.name + ")"}});
        }
        charts.push_back(json{{"id", "chart-demo-surface"},
                              {"data", traces},
                              {"layout", layout("Time (s)", "Surface stress (MPa)")}});
    }

    // ------------------------------------------------------------------
    // Hot-spot histories for linear and quadratic extrapolation
    // ------------------------------------------------------------------
    {
        const auto* linear = firstWithMethod(demo, true);
        const auto* quadratic = firstWithMethod(demo, false);
        json traces = json::array();
        if (linear != nullptr && linear->result.primary() != nullptr) {
            const auto& pipeline = linear->result.primary()->pipeline;
            const auto series =
                downsample(demo.dataset.time(), pipeline.hot_spot_corrected_mpa);
            traces.push_back(json{{"x", series["x"]},
                                  {"y", series["y"]},
                                  {"type", "scatter"},
                                  {"mode", "lines"},
                                  {"name", "Linear extrapolation (VA and CA share this history)"},
                                  {"line", {{"color", scenarioColor(DemoScenario::LinearVA)}}}});
        }
        if (quadratic != nullptr && quadratic->result.primary() != nullptr) {
            const auto& pipeline = quadratic->result.primary()->pipeline;
            const auto series =
                downsample(demo.dataset.time(), pipeline.hot_spot_corrected_mpa);
            traces.push_back(json{{"x", series["x"]},
                                  {"y", series["y"]},
                                  {"type", "scatter"},
                                  {"mode", "lines"},
                                  {"name", "Quadratic extrapolation (VA and CA share this history)"},
                                  {"line", {{"color", scenarioColor(DemoScenario::QuadraticVA)}}}});
        }
        charts.push_back(json{{"id", "chart-demo-hotspot"},
                              {"data", traces},
                              {"layout", layout("Time (s)", "Corrected hot-spot stress (MPa)")}});
    }

    // ------------------------------------------------------------------
    // Extrapolation comparison at the time of maximum surface stress
    // ------------------------------------------------------------------
    {
        json traces = json::array();
        const auto* linear = firstWithMethod(demo, true);
        const auto* quadratic = firstWithMethod(demo, false);
        auto addMethod = [&](const DemoScenarioResult* scenario, const std::string& name,
                             const std::string& color) {
            if (scenario == nullptr || scenario->result.primary() == nullptr) return;
            const auto& pipeline = scenario->result.primary()->pipeline;
            if (pipeline.reference_ratios.empty() ||
                pipeline.reference_stress_at_max_mpa.size() !=
                    pipeline.reference_ratios.size()) {
                return;
            }
            json fitX = json::array();
            json fitY = json::array();
            for (int i = 0; i <= 120; ++i) {
                const double x = 1.5 * static_cast<double>(i) / 120.0;
                fitX.push_back(x);
                fitY.push_back(lagrangeEvaluate(pipeline.reference_ratios,
                                                pipeline.reference_stress_at_max_mpa, x));
            }
            traces.push_back(json{{"x", fitX},
                                  {"y", fitY},
                                  {"type", "scatter"},
                                  {"mode", "lines"},
                                  {"name", name + " fitted polynomial"},
                                  {"line", {{"color", color}}}});
            traces.push_back(json{{"x", pipeline.reference_ratios},
                                  {"y", pipeline.reference_stress_at_max_mpa},
                                  {"type", "scatter"},
                                  {"mode", "markers"},
                                  {"name", name + " reference points"},
                                  {"marker", {{"color", color}, {"size", 9},
                                              {"line", {{"color", "#ffffff"}, {"width", 1}}}}}});
            traces.push_back(json{{"x", json::array({0.0})},
                                  {"y", json::array({pipeline.max_hot_spot_uncorrected_mpa})},
                                  {"type", "scatter"},
                                  {"mode", "markers"},
                                  {"name", name + " extrapolated hot spot at x/t = 0"},
                                  {"marker", {{"color", color}, {"size", 14},
                                              {"symbol", "star"},
                                              {"line", {{"color", "#ffffff"}, {"width", 1}}}}}});
        };
        addMethod(linear, "Linear", scenarioColor(DemoScenario::LinearVA));
        addMethod(quadratic, "Quadratic", scenarioColor(DemoScenario::QuadraticVA));

        json chartLayout = layout("Reference distance ratio x/t",
                                  "Surface stress at time of maximum (MPa)");
        chartLayout["shapes"] = json::array({verticalShape(0.0, "weld toe", "#94a3b8")});
        charts.push_back(json{{"id", "chart-demo-extrapolation"},
                              {"data", traces},
                              {"layout", chartLayout}});
    }

    // ------------------------------------------------------------------
    // Rainflow histograms
    // ------------------------------------------------------------------
    {
        json traces = json::array();
        for (const auto& scenario : demo.scenarios) {
            const auto* primary = scenario.result.primary();
            if (primary == nullptr) continue;
            json x = json::array();
            json y = json::array();
            for (const auto& bin : primary->pipeline.histogram.bins) {
                x.push_back(bin.range_mpa);
                y.push_back(bin.cycles);
            }
            traces.push_back(json{{"x", x},
                                  {"y", y},
                                  {"type", "scatter"},
                                  {"mode", "lines+markers"},
                                  {"name", scenario.title},
                                  {"line", {{"color", scenarioColor(scenario.scenario)}}},
                                  {"marker", {{"color", scenarioColor(scenario.scenario)},
                                              {"size", 6}}}});
        }
        json chartLayout = layout("Stress range (MPa)", "Cycles in bin");
        chartLayout["shapes"] = json::array(
            {verticalShape(demo.cutOffStressMpa(), "VA cut-off", "#c58a32"),
             verticalShape(demo.kneeStressMpa(), "S-N knee", "#b3261e")});
        charts.push_back(json{{"id", "chart-demo-rainflow"},
                              {"data", traces},
                              {"layout", chartLayout}});
    }

    // ------------------------------------------------------------------
    // S-N curves and the scenario bins
    // ------------------------------------------------------------------
    {
        json traces = json::array();
        const auto* reference = firstWithMethod(demo, true);
        auto addCurve = [&](FatigueConvention convention, const std::string& name,
                            const std::string& color, const std::string& dash) {
            if (reference == nullptr) return;
            auto parameters = reference->configuration.sn;
            parameters.convention = convention;
            SNCurve curve(parameters);
            json primaryX = json::array();
            json primaryY = json::array();
            json secondaryX = json::array();
            json secondaryY = json::array();
            const double lower = std::max(1.0, curve.cutOffStressMpa() * 0.9);
            const double upper = 200.0;
            const int count = 260;
            for (int i = 0; i <= count; ++i) {
                const double t = static_cast<double>(i) / static_cast<double>(count);
                const double range = lower * std::pow(upper / lower, t);
                const auto life = curve.evaluate(range);
                if (!life.contributes) continue;
                if (life.branch == SNBranch::Secondary) {
                    secondaryX.push_back(range);
                    secondaryY.push_back(life.cycles_to_failure);
                } else {
                    primaryX.push_back(range);
                    primaryY.push_back(life.cycles_to_failure);
                }
            }
            traces.push_back(json{{"x", primaryX},
                                  {"y", primaryY},
                                  {"type", "scatter"},
                                  {"mode", "lines"},
                                  {"name", name + " primary branch" + (convention ==
                                                                       FatigueConvention::
                                                                           ConstantAmplitude
                                                                   ? " (CA stops at knee)"
                                                                   : "")},
                                  {"line", {{"color", color}, {"dash", dash}}}});
            if (!secondaryX.empty()) {
                traces.push_back(json{{"x", secondaryX},
                                      {"y", secondaryY},
                                      {"type", "scatter"},
                                      {"mode", "lines"},
                                      {"name", name + " secondary branch"},
                                      {"line", {{"color", color}, {"dash", "dot"}}}});
            }
        };
        addCurve(FatigueConvention::VariableAmplitude, "VA", "#245a7a", "solid");
        addCurve(FatigueConvention::ConstantAmplitude, "CA", "#c58a32", "dash");

        for (const auto& scenario : demo.scenarios) {
            const auto* primary = scenario.result.primary();
            if (primary == nullptr) continue;
            SNCurve curve(scenario.configuration.sn);
            json x = json::array();
            json y = json::array();
            for (const auto& bin : primary->pipeline.histogram.bins) {
                const auto life = curve.evaluate(bin.range_mpa);
                if (!life.contributes || !(life.cycles_to_failure > 0.0)) continue;
                x.push_back(bin.range_mpa);
                y.push_back(life.cycles_to_failure);
            }
            traces.push_back(json{{"x", x},
                                  {"y", y},
                                  {"type", "scatter"},
                                  {"mode", "markers"},
                                  {"name", scenario.title + " bins"},
                                  {"marker", {{"color", scenarioColor(scenario.scenario)},
                                              {"size", 8},
                                              {"symbol", "circle-open"},
                                              {"line", {{"width", 2}}}}}});
        }
        charts.push_back(json{{"id", "chart-demo-sn"},
                              {"data", traces},
                              {"layout", layout("Stress range (MPa)", "Cycles to failure N",
                                                true, true)}});
    }

    // ------------------------------------------------------------------
    // Miner damage
    // ------------------------------------------------------------------
    {
        json x = json::array();
        json y = json::array();
        json text = json::array();
        json colors = json::array();
        for (const auto& scenario : demo.scenarios) {
            const auto* primary = scenario.result.primary();
            x.push_back(scenario.title);
            y.push_back(primary == nullptr ? 0.0 : primary->pipeline.damage.total_damage);
            text.push_back(primary == nullptr
                               ? "n/a"
                               : fmtScientific(primary->pipeline.damage.total_damage, 4));
            colors.push_back(scenarioColor(scenario.scenario));
        }
        json trace = json{{"x", x},
                          {"y", y},
                          {"type", "bar"},
                          {"text", text},
                          {"textposition", "auto"},
                          {"name", "Miner damage D"},
                          {"marker", {{"color", colors}}}};
        charts.push_back(json{{"id", "chart-demo-damage"},
                              {"data", json::array({trace})},
                              {"layout", layout("Scenario", "Miner damage D")}});
    }

    // ------------------------------------------------------------------
    // Thickness correction
    // ------------------------------------------------------------------
    {
        json uncorrected = json::array();
        json corrected = json::array();
        json labels = json::array();
        for (const auto& scenario : demo.scenarios) {
            const auto* primary = scenario.result.primary();
            labels.push_back(scenario.title);
            uncorrected.push_back(primary == nullptr
                                      ? 0.0
                                      : primary->pipeline.hot_spot_range_uncorrected_mpa);
            corrected.push_back(primary == nullptr
                                    ? 0.0
                                    : primary->pipeline.hot_spot_range_corrected_mpa);
        }
        json traces = json::array();
        traces.push_back(json{{"x", labels},
                              {"y", uncorrected},
                              {"type", "bar"},
                              {"name", "Uncorrected range"},
                              {"marker", {{"color", "#94a3b8"}}}});
        traces.push_back(json{{"x", labels},
                              {"y", corrected},
                              {"type", "bar"},
                              {"name", "Corrected range"},
                              {"marker", {{"color", "#245a7a"}}}});
        charts.push_back(json{{"id", "chart-demo-thickness"},
                              {"data", traces},
                              {"layout", layout("Scenario", "Hot-spot stress range (MPa)")}});
    }

    // ------------------------------------------------------------------
    // Robustness sensitivity
    // ------------------------------------------------------------------
    {
        json labels = json::array();
        json nominal = json::array();
        json low = json::array();
        json high = json::array();
        for (const auto& scenario : demo.scenarios) {
            labels.push_back(scenario.title);
            if (scenario.result.robustness.empty()) {
                nominal.push_back(0.0);
                low.push_back(0.0);
                high.push_back(0.0);
                continue;
            }
            const auto& study = scenario.result.robustness.front();
            const auto* primary = scenario.result.primary();
            nominal.push_back(primary == nullptr ? 0.0 : primary->pipeline.damage.total_damage);
            low.push_back(study.sampled_damage_min);
            high.push_back(study.sampled_damage_max);
        }
        json traces = json::array();
        traces.push_back(json{{"x", labels},
                              {"y", low},
                              {"type", "bar"},
                              {"name", "Sampled damage minimum"},
                              {"marker", {{"color", "#8fb8c9"}}}});
        traces.push_back(json{{"x", labels},
                              {"y", nominal},
                              {"type", "bar"},
                              {"name", "Nominal damage"},
                              {"marker", {{"color", "#245a7a"}}}});
        traces.push_back(json{{"x", labels},
                              {"y", high},
                              {"type", "bar"},
                              {"name", "Sampled damage maximum"},
                              {"marker", {{"color", "#0f766e"}}}});
        charts.push_back(json{{"id", "chart-demo-robustness"},
                              {"data", traces},
                              {"layout", layout("Scenario", "Miner damage D (sampled grid)")}});
    }

    // ------------------------------------------------------------------
    // Build the HTML document
    // ------------------------------------------------------------------
    std::ostringstream html;
    html << "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\">"
         << "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
         << "<title>HSA-UQ Classroom Demonstration Report</title><style>" << R"CSS(
:root{--bg:#f4f6f8;--surface:#ffffff;--surface-2:#f8fafc;--surface-3:#eef2f6;--border:#d9e1e8;--text:#17212f;--text-2:#526174;--primary:#245a7a;--teal:#0f766e;--amber:#c58a32;--red:#b3261e;--sidebar:#f7f9fb;}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.6 "Segoe UI Variable Text","Segoe UI","Noto Sans",Arial,sans-serif}
.report-shell{display:grid;grid-template-columns:260px minmax(0,1fr);min-height:100vh}
.report-nav{background:var(--sidebar);color:#314154;padding:28px 22px;position:sticky;top:0;height:100vh;overflow:auto;border-right:1px solid var(--border)}
.report-nav .brand{font-weight:700;font-size:22px;color:var(--text)}.report-nav .sub{color:#58697c;font-size:12px;margin:6px 0 22px}
.report-nav a{display:block;color:#314154;text-decoration:none;padding:8px 10px;font-size:13px;border-radius:6px}.report-nav a:hover{background:var(--surface-3)}
.report-main{max-width:1280px;width:100%;padding:34px 44px 80px}
.report-header{border-bottom:1px solid var(--border);padding-bottom:20px;margin-bottom:22px}
.report-header h1{font-size:30px;line-height:1.2;margin:0 0 8px}.meta{color:var(--text-2);font-size:13px}
.banner{background:#8e1e17;color:#ffffff;font-weight:700;letter-spacing:.02em;padding:14px 18px;border-radius:6px;margin:0 0 18px;font-size:14px}
.banner.secondary{background:#7a4a08;margin-top:10px}
.report-section{background:var(--surface);border:1px solid var(--border);border-radius:8px;padding:26px 30px;margin:18px 0}
.report-section h2{font-size:20px;margin:0 0 14px;padding-bottom:10px;border-bottom:1px solid var(--border)}
.report-section h3{font-size:16px;margin:22px 0 8px}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(175px,1fr));gap:12px;margin:18px 0}
.card{background:var(--surface);border:1px solid var(--border);border-left:3px solid var(--primary);border-radius:6px;padding:16px 18px}
.card .label{font-size:12px;font-weight:600;color:var(--text-2)}.card .value{font-size:23px;font-weight:700;margin-top:4px}.card .unit{font-size:12px;color:var(--text-2)}
.card.ok{border-left-color:var(--teal)}.card.warn{border-left-color:var(--amber)}.card.critical{border-left-color:var(--red)}
table{width:100%;border-collapse:collapse;margin:12px 0;font-size:13px}th,td{border:1px solid var(--border);padding:8px 10px;text-align:left;vertical-align:top}th{background:var(--surface-3);font-weight:600}tbody tr:nth-child(even){background:var(--surface-2)}
.figure{margin:20px 0 26px}.figure-title{font-weight:600;font-size:14px;margin-bottom:6px}.figure-note{font-size:12px;color:var(--text-2);margin-top:6px}.chart{height:400px;border:1px solid var(--border);border-radius:6px;background:var(--surface)}
.note{background:#e9f2f8;border-left:3px solid var(--primary);border-radius:4px;padding:10px 14px;margin:12px 0;font-size:13px}
.note.warn{background:#fbf1e2;border-left-color:var(--amber)}.note.critical{background:#fbe9e8;border-left-color:var(--red)}.note.ok{background:#e7f5f2;border-left-color:var(--teal)}
.pass{color:#0a5b55;font-weight:600}.fail{color:#8e1e17;font-weight:600}
code,pre{font-family:"Cascadia Mono",Consolas,"Courier New",monospace;font-size:12px}pre{background:var(--surface-2);border:1px solid var(--border);padding:14px;overflow:auto;border-radius:6px}
.small{font-size:12px;color:var(--text-2)}
@media (max-width:900px){.report-shell{grid-template-columns:1fr}.report-nav{position:static;height:auto}.report-main{padding:24px}}
@media print{.report-nav{display:none}.report-shell{display:block}.report-main{max-width:none;padding:0}.report-section{break-inside:avoid;border:0;padding:12px 0}.chart{height:330px}body{background:#fff}}
)CSS" << "</style></head><body><div class=\"report-shell\"><nav class=\"report-nav\">"
         << "<div class=\"brand\">HSA-UQ</div><div class=\"sub\">Classroom Demonstration</div>"
         << "<a href=\"#overview\">Overview</a><a href=\"#validation\">Validation</a>"
         << "<a href=\"#histories\">Stress histories</a>"
         << "<a href=\"#extrapolation\">Extrapolation comparison</a>"
         << "<a href=\"#rainflow\">Rainflow</a><a href=\"#sn\">S-N curves</a>"
         << "<a href=\"#damage\">Miner damage</a>"
         << "<a href=\"#thickness\">Thickness correction</a>"
         << "<a href=\"#robustness\">Robustness</a>"
         << "<a href=\"#audit\">Audit and provenance</a>"
         << "<a href=\"#fea\">FEA mesh study</a>"
         << "<a href=\"#limitations\">Limitations</a></nav><main class=\"report-main\">";

    html << "<header class=\"report-header\"><h1>Welded Plate Fatigue &mdash; Classroom "
            "Demonstration</h1><div class=\"meta\">HSA-UQ "
         << htmlEscape(demo.softwareVersion) << " &middot; generated "
         << htmlEscape(demo.generatedUtc) << " &middot; workspace <code>"
         << htmlEscape(pathText(demo.workspaceRoot)) << "</code></div></header>";

    html << "<div class=\"banner\">" << htmlEscape(kBanner) << "</div>";
    html << "<div class=\"note warn\"><strong>What this report is.</strong> A deterministic "
            "analytical stress field was pushed through the real HSA-UQ computational engine four "
            "times (linear/quadratic extrapolation crossed with VA/CA S-N convention). Every "
            "number below comes from that engine. No finite-element mesh, convergence study, "
            "contour plot or experimental measurement is contained or implied.</div>";

    // Overview ----------------------------------------------------------
    {
        std::ostringstream body;
        const auto* linearVA = demo.linearVA();
        const auto* quadraticVA = demo.quadraticVA();
        auto damageOf = [](const DemoScenarioResult* scenario) {
            return scenario == nullptr || scenario->result.primary() == nullptr
                       ? 0.0
                       : scenario->result.primary()->pipeline.damage.total_damage;
        };
        auto rangeOf = [](const DemoScenarioResult* scenario) {
            return scenario == nullptr || scenario->result.primary() == nullptr
                       ? 0.0
                       : scenario->result.primary()->pipeline.hot_spot_range_corrected_mpa;
        };
        body << "<div class=\"cards\">"
             << card("Validation checks passed",
                     std::to_string(demo.validation.passed) + " / " +
                         std::to_string(demo.validation.passed + demo.validation.failed),
                     "", demo.validation.allPassed() ? "ok" : "critical")
             << card("Linear hot-spot range", fmt(rangeOf(linearVA), 5), "MPa")
             << card("Quadratic hot-spot range", fmt(rangeOf(quadraticVA), 5), "MPa")
             << card("Linear VA damage", fmtScientific(damageOf(linearVA), 4), "", "ok")
             << card("Quadratic VA damage", fmtScientific(damageOf(quadraticVA), 4), "", "ok")
             << card("S-N knee / cut-off",
                     fmt(demo.kneeStressMpa(), 3) + " / " + fmt(demo.cutOffStressMpa(), 3), "MPa")
             << "</div>";
        body << "<p>The demonstration scenario is a welded steel plate assessed with the IIW type "
                "&ldquo;a&rdquo; structural hot-spot procedure: FAT 90 MPa, m<sub>1</sub> = 3, "
                "m<sub>2</sub> = 5, N<sub>C</sub> = 2&times;10<sup>6</sup>, N<sub>knee</sub> = "
                "1&times;10<sup>7</sup>, N<sub>cut</sub> = 1&times;10<sup>8</sup>, plate thickness "
                "30 mm, reference thickness 25 mm and n<sub>t</sub> = 0.2. The input surface field "
                "is &sigma;(x/t,t) = a(t) + b(t)(x/t) + c(t)(x/t)<sup>2</sup> sampled at "
                "x/t = 0.4, 0.9, 1.0 and 1.4.</p>";
        body << "<div class=\"note\"><strong>Deterministic by construction.</strong> The block "
                "program is 8 cycles at &plusmn;45 MPa, 10 cycles at &plusmn;21 MPa and 12 cycles "
                "at &plusmn;12 MPa, with b = 0.15a and c = 0.25a. It produces 2481 samples at "
                "0.02 s spacing. The same binary regenerates the same CSV and the same numbers on "
                "every run.</div>";

        std::vector<std::vector<std::string>> rows;
        for (const auto& scenario : demo.scenarios) {
            const auto* primary = scenario.result.primary();
            if (primary == nullptr) {
                rows.push_back({htmlEscape(scenario.title), "n/a", "n/a", "n/a", "n/a", "n/a"});
                continue;
            }
            const auto& pipeline = primary->pipeline;
            rows.push_back(
                {htmlEscape(scenario.title),
                 htmlEscape(scenario.configuration.extrapolation.method),
                 toString(scenario.configuration.sn.convention),
                 fmt(pipeline.hot_spot_range_uncorrected_mpa, 5),
                 fmt(pipeline.thickness_factor, 8),
                 fmt(pipeline.hot_spot_range_corrected_mpa, 5),
                 fmt(pipeline.histogram.total_cycles, 3),
                 fmtScientific(pipeline.damage.total_damage, 5),
                 pipeline.damage.critical ? "<span class=\"fail\">D &ge; 1</span>"
                                          : "<span class=\"pass\">D &lt; 1</span>"});
        }
        body << table(rows, {"Scenario", "Extrapolation", "Convention", "Uncorrected range (MPa)",
                             "Thickness factor", "Corrected range (MPa)", "Rainflow cycles",
                             "Miner damage D", "Criticality"});
        body << "<p class=\"small\">Damage below D = 1 is not a safety certification. D = 1 is the "
                "conventional Miner design index used by the code check, not a universal physical "
                "failure threshold.</p>";
        if (!demo.warnings.empty()) {
            for (const auto& warning : demo.warnings) {
                body << "<div class=\"note warn\">" << htmlEscape(warning) << "</div>";
            }
        }
        html << section("overview", "Overview", body.str());
    }

    // Validation --------------------------------------------------------
    {
        std::ostringstream body;
        body << "<p>Each check is recomputed from the stored engine output. Results are also "
                "written to <code>audit/demo_validation.json</code>.</p>";
        std::vector<std::vector<std::string>> rows;
        for (const auto& check : demo.validation.checks) {
            rows.push_back({check.passed ? "<span class=\"pass\">PASS</span>"
                                         : "<span class=\"fail\">FAIL</span>",
                            "<code>" + htmlEscape(check.id) + "</code>",
                            htmlEscape(check.description), htmlEscape(check.expected),
                            htmlEscape(check.actual),
                            check.notes.empty() ? std::string("&mdash;")
                                                : htmlEscape(check.notes)});
        }
        body << table(rows, {"Status", "Check", "Description", "Expected", "Actual", "Notes"});
        body << "<div class=\"note " << (demo.validation.allPassed() ? "ok" : "critical") << "\">"
             << htmlEscape(std::to_string(demo.validation.passed) + " passed, " +
                           std::to_string(demo.validation.failed) + " failed.")
             << (demo.validation.allPassed()
                     ? " The analytical expectations, rainflow regions, thickness factor, Miner "
                       "sum and in-process determinism recheck all agree."
                     : " At least one expectation did not agree. Do not present the result as "
                       "validated.")
             << "</div>";
        html << section("validation", "Validation against analytical expectations", body.str());
    }

    // Histories ---------------------------------------------------------
    {
        std::ostringstream body;
        body << chart("chart-demo-surface", "Surface stress at the four IIW reference locations",
                      "Four columns of the deterministic synthetic dataset. These are "
                      "interpolated analytical values, not measured or finite-element stresses.");
        body << chart("chart-demo-hotspot", "Corrected hot-spot stress history",
                      "The real extrapolation pipeline applied to the four reference histories. "
                      "VA and CA differ in S-N evaluation, not in the stress history.");
        html << section("histories", "Stress histories", body.str());
    }

    // Extrapolation -----------------------------------------------------
    {
        std::ostringstream body;
        body << "<p>IIW extrapolation is evaluated at the weld toe, x/t = 0. The linear method "
                "uses the points at x/t = 0.4 and 1.0 with weights 5/3 and &minus;2/3. The "
                "quadratic method uses x/t = 0.4, 0.9 and 1.4 with weights 63/25, &minus;56/25 "
                "and 18/25. Because the synthetic field is exactly quadratic, both methods "
                "recover a closed-form hot-spot range (81 MPa linear, 90 MPa quadratic) even "
                "though their reference points differ.</p>";
        body << chart("chart-demo-extrapolation",
                      "Extrapolation to the weld toe at the time of maximum stress",
                      "Markers are the actual reference stresses used by the engine; the star is "
                      "the extrapolated value at x/t = 0. Polynomials are reconstructed only for "
                      "display and are not additional engine results.");
        std::vector<std::vector<std::string>> rows;
        for (const auto& scenario : demo.scenarios) {
            const auto* primary = scenario.result.primary();
            if (primary == nullptr) continue;
            const auto& weights = primary->pipeline.weights;
            std::ostringstream ratios;
            std::ostringstream values;
            for (std::size_t i = 0; i < weights.ratios.size(); ++i) {
                if (i != 0) {
                    ratios << ", ";
                    values << ", ";
                }
                ratios << fmt(weights.ratios[i], 3);
                values << fmt(weights.weights[i], 8);
            }
            rows.push_back({htmlEscape(scenario.title), ratios.str(), values.str(),
                            weights.nominal_configuration ? "yes" : "no",
                            fmt(primary->pipeline.hot_spot_range_uncorrected_mpa, 8)});
        }
        body << table(rows, {"Scenario", "Reference x/t", "Applied weights", "Nominal IIW",
                             "Uncorrected range (MPa)"});
        html << section("extrapolation", "Extrapolation comparison", body.str());
    }

    // Rainflow ----------------------------------------------------------
    {
        std::ostringstream body;
        body << "<p>The four-point rainflow count is applied to the corrected hot-spot history. "
                "The block program was designed so that every scenario contains cycles below the "
                "VA cut-off, cycles on the secondary branch between cut-off and knee, and cycles "
                "above the knee. The vertical dotted lines mark "
             << fmt(demo.cutOffStressMpa(), 4) << " MPa (cut-off) and "
             << fmt(demo.kneeStressMpa(), 4) << " MPa (knee).</p>";
        body << chart("chart-demo-rainflow", "Rainflow range histogram",
                      "Range versus cycles for each scenario. Overlapping VA and CA curves are "
                      "expected because the stress history is identical; the convention changes "
                      "how the bins are converted to damage.");
        std::vector<std::vector<std::string>> rows;
        for (const auto& scenario : demo.scenarios) {
            const auto* primary = scenario.result.primary();
            if (primary == nullptr) continue;
            const auto& histogram = primary->pipeline.histogram;
            const double below = regionCycles(histogram, -1.0, scenario.cutOffStressMpa);
            const double middle =
                regionCycles(histogram, scenario.cutOffStressMpa, scenario.kneeStressMpa);
            const double above = regionCycles(histogram, scenario.kneeStressMpa, -1.0);
            rows.push_back({htmlEscape(scenario.title), fmt(below, 3), fmt(middle, 3),
                            fmt(above, 3),
                            fmt(static_cast<double>(histogram.full_cycle_count), 0),
                            fmt(static_cast<double>(histogram.half_cycle_count), 0),
                            fmt(histogram.total_cycles, 3)});
        }
        body << table(rows, {"Scenario", "Below cut-off (cycles)", "Cut-off to knee (cycles)",
                             "Above knee (cycles)", "Full cycles", "Half cycles", "Total"});
        body << "<div class=\"note\"><strong>Appendix A check.</strong> The reversal sequence "
                "[0, 5, &minus;3, 4, &minus;3, 6, 0] reproduces the thesis four-point example: "
                "one full cycle of range 7 MPa and mean 0.5 MPa, plus four residual half-cycles "
                "of range 5, 8, 9 and 6 MPa.</div>";
        html << section("rainflow", "Rainflow counting", body.str());
    }

    // S-N ---------------------------------------------------------------
    {
        std::ostringstream body;
        body << "<p>VA uses the primary branch above the knee and the shallower secondary branch "
                "between cut-off and knee. CA uses only the primary branch and treats ranges "
                "below the knee as non-damaging. This is why CA damage is lower than VA damage "
                "for the same stress history, and why the low-amplitude block contributes in VA "
                "but not in CA.</p>";
        body << chart("chart-demo-sn", "S-N curves and the counted bins",
                      "Open circles show where each scenario's rainflow bins fall on its own S-N "
                      "curve. Both axes are logarithmic.");
        std::vector<std::vector<std::string>> rows;
        rows.push_back({"FAT / m1 / m2",
                        fmt(demo.scenarios.front().configuration.sn.fatigue_class_mpa, 3) + " MPa / " +
                            fmt(demo.scenarios.front().configuration.sn.m1, 3) + " / " +
                            fmt(demo.scenarios.front().configuration.sn.m2, 3)});
        rows.push_back({"N_C / N_knee / N_cut",
                        fmtScientific(demo.scenarios.front().configuration.sn.n_c, 3) + " / " +
                            fmtScientific(demo.scenarios.front().configuration.sn.n_knee, 3) +
                            " / " +
                            fmtScientific(demo.scenarios.front().configuration.sn.n_cut, 3)});
        rows.push_back({"Knee stress (range)", fmt(demo.kneeStressMpa(), 6) + " MPa"});
        rows.push_back({"VA cut-off stress (range)", fmt(demo.cutOffStressMpa(), 6) + " MPa"});
        body << table(rows, {"Parameter", "Value"});
        html << section("sn", "S-N curves", body.str());
    }

    // Damage ------------------------------------------------------------
    {
        std::ostringstream body;
        body << chart("chart-demo-damage", "Miner damage by scenario",
                      "D is the sum of n_i / N_i over the counted bins. The absolute values are "
                      "tiny because the demonstration history contains only 30 cycles.");
        const auto* linearVA = demo.linearVA();
        if (linearVA != nullptr && linearVA->result.primary() != nullptr) {
            const auto& damage = linearVA->result.primary()->pipeline.damage;
            std::vector<std::vector<std::string>> rows;
            for (const auto& contribution : damage.per_bin) {
                rows.push_back({fmt(contribution.range_mpa, 4), fmt(contribution.mean_mpa, 4),
                                fmt(contribution.cycles, 3),
                                contribution.contributes ? fmtScientific(contribution.fatigue_life, 5)
                                                         : std::string("not damaging"),
                                fmtScientific(contribution.contribution, 6),
                                htmlEscape(contribution.branch)});
            }
            body << "<h3>Linear + VA bin contributions</h3>";
            body << table(rows, {"Range (MPa)", "Mean (MPa)", "Cycles", "N at range", "n/N",
                                 "S-N branch"});
            body << "<p class=\"small\">Cycles below the cut-off are counted but carry no damage "
                    "under VA. Under CA, every range below the knee is non-damaging.</p>";
        }
        body << "<div class=\"note\">Miner's rule is a linear damage accumulation model. The "
                "computed D is an engineering index for the supplied history, not a prediction of "
                "crack initiation time.</div>";
        html << section("damage", "Miner damage", body.str());
    }

    // Thickness ---------------------------------------------------------
    {
        std::ostringstream body;
        const double tRef = demo.scenarios.front().configuration.thickness_correction.t_ref_mm;
        const double nt = demo.scenarios.front().configuration.thickness_correction.n_t;
        const double thickness = demo.scenarios.front().configuration.geometry.plate_thickness_mm;
        const double expected = std::pow(tRef / thickness, nt);
        const double actual =
            demo.scenarios.front().result.primary() == nullptr
                ? 0.0
                : demo.scenarios.front().result.primary()->pipeline.thickness_factor;
        body << "<p>The thickness correction multiplies the extrapolated hot-spot stress by "
                "(t<sub>ref</sub>/t)<sup>n<sub>t</sub></sup>. With t<sub>ref</sub> = "
             << fmt(tRef, 4) << " mm, t = " << fmt(thickness, 4) << " mm and n<sub>t</sub> = "
             << fmt(nt, 4) << ", the factor is "
             << fmt(expected, 12) << ". The engine stores " << fmt(actual, 12) << ".</p>";
        body << chart("chart-demo-thickness", "Uncorrected and corrected hot-spot ranges",
                      "The corrected range is the uncorrected range multiplied by the same "
                      "thickness factor in every scenario.");
        body << "<div class=\"note warn\">The correction is a codified stress-scaling rule. It "
                "does not change the rainflow count and it does not add a size-effect "
                "uncertainty model.</div>";
        html << section("thickness", "Thickness correction", body.str());
    }

    // Robustness --------------------------------------------------------
    {
        std::ostringstream body;
        body << "<p>The engine re-ran each scenario on a deterministic grid of reference-distance "
                "perturbations. This is a sampled sensitivity study: it reports the minimum and "
                "maximum damage observed on that grid. It is not a rigorous interval bound and it "
                "is not probabilistic uncertainty propagation. For the quadratic method the "
                "nonlinear Lagrange weights can make the sampled stress range fall outside the "
                "nominal range even when the damage bounds contain the nominal result; that "
                "behaviour is reported rather than hidden.</p>";
        std::vector<std::vector<std::string>> rows;
        for (const auto& scenario : demo.scenarios) {
            if (scenario.result.robustness.empty()) {
                rows.push_back({htmlEscape(scenario.title), "unavailable", "unavailable",
                                "unavailable", "unavailable", "unavailable"});
                continue;
            }
            const auto& study = scenario.result.robustness.front();
            rows.push_back(
                {htmlEscape(scenario.title), std::to_string(study.samples.size()),
                 fmtScientific(study.sampled_damage_min, 5) + " to " +
                     fmtScientific(study.sampled_damage_max, 5),
                 fmt(study.sampled_stress_range_min, 3) + " to " +
                     fmt(study.sampled_stress_range_max, 3) + " MPa",
                 study.stress_containment_ok ? "<span class=\"pass\">yes</span>"
                                             : "<span class=\"fail\">no</span>",
                 study.damage_containment_ok ? "<span class=\"pass\">yes</span>"
                                             : "<span class=\"fail\">no</span>"});
        }
        body << chart("chart-demo-robustness", "Sampled damage sensitivity",
                      "Bars show the sampled damage range and the nominal damage for each "
                      "scenario. These are deterministic samples, not confidence intervals.");
        body << table(rows, {"Scenario", "Samples", "Sampled damage range",
                             "Sampled stress range", "Nominal stress contained",
                             "Nominal damage contained"});
        body << "<div class=\"note warn\">Do not describe these values as bounds, quantiles or "
                "confidence intervals. They describe only the executed grid.</div>";
        html << section("robustness", "Robustness sensitivity", body.str());
    }

    // Audit -------------------------------------------------------------
    {
        std::ostringstream body;
        std::vector<std::vector<std::string>> rows{
            {"Generated (UTC)", htmlEscape(demo.generatedUtc)},
            {"Software", htmlEscape(demo.softwareVersion)},
            {"Compiler", htmlEscape(demo.compiler)},
            {"Build type", htmlEscape(demo.buildType)},
            {"Workspace", "<code>" + htmlEscape(pathText(demo.workspaceRoot)) + "</code>"},
            {"Dataset", "<code>" + htmlEscape(pathText(demo.datasetPath)) + "</code>"},
            {"Dataset SHA-256", "<code>" + htmlEscape(demo.datasetSha256) + "</code>"},
            {"Manifest", "<code>" + htmlEscape(pathText(demo.manifestPath)) + "</code>"},
            {"Validation document", "<code>" + htmlEscape(pathText(demo.validationPath)) +
                                        "</code>"}};
        body << table(rows, {"Field", "Value"});
        std::vector<std::vector<std::string>> runRows;
        for (const auto& scenario : demo.scenarios) {
            runRows.push_back({htmlEscape(scenario.title),
                               "<code>" + htmlEscape(pathText(scenario.runDirectory)) + "</code>",
                               "<code>" + htmlEscape(scenario.configurationSha256) + "</code>",
                               "<code>" + htmlEscape(scenario.resultsSha256) + "</code>",
                               "<code>" + htmlEscape(scenario.deterministicAuditSha256) +
                                   "</code>"});
        }
        body << "<h3>Per-run hashes</h3>";
        body << table(runRows, {"Scenario", "Run directory", "Configuration SHA-256",
                               "Results SHA-256", "Audit SHA-256"});
        body << "<div class=\"note\"><strong>Reproduction.</strong> Run the demonstration again "
                "from the same binary. The dataset, configurations, results and deterministic "
                "audit records are rebuilt in the isolated <code>ClassroomDemo</code> workspace; "
                "user projects are never touched. The report hash is computed after this file is "
                "written and recorded in <code>audit/demo_manifest.json</code>.</div>";
        html << section("audit", "Audit and provenance", body.str());
    }

    // FEA ---------------------------------------------------------------
    {
        std::ostringstream body;
        body << "<div class=\"banner secondary\">FEA MESH STUDY - EXTERNAL SOLVER DATA "
                "REQUIRED</div>";
        body << "<p>No finite-element model was run for this demonstration. The application does "
                "not fabricate a mesh, a convergence curve, a contour plot or a solver log. A mesh "
                "study can only be shown when an external solver has produced the required "
                "data.</p>";
        body << table({{"Mesh density", "not available"},
                       {"Convergence trend", "not available"},
                       {"Stress contours", "not available"},
                       {"Solver identification", "not available"},
                       {"Status", "<span class=\"fail\">external solver data required</span>"}},
                      {"FEA evidence", "Status"});
        html << section("fea", "FEA mesh study", body.str());
    }

    // Limitations -------------------------------------------------------
    {
        std::ostringstream body;
        body << "<ul>"
                "<li>The input is a synthetic analytical field, not finite-element or "
                "experimental data.</li>"
                "<li>The case is a flat welded plate with an IIW type &ldquo;a&rdquo; hot spot. "
                "It is not a general weld-root or notch stress assessment.</li>"
                "<li>Miner damage D &ge; 1 is a codified design index, not a universal physical "
                "failure threshold.</li>"
                "<li>Robustness results are sampled deterministic sensitivity, not rigorous "
                "bounds and not probabilistic uncertainty.</li>"
                "<li>The demonstration does not model residual stress, mean-stress correction, "
                "multi-axial fatigue, crack growth, corrosion, temperature or loading-sequence "
                "effects beyond the specified CA/VA convention.</li>"
                "<li>The report is offline and self-contained; it does not contact a network "
                "service.</li>"
                "</ul>";
        html << section("limitations", "Known limitations", body.str());
    }

    html << "<p class=\"small\">End of HSA-UQ classroom demonstration report. "
         << htmlEscape(kBanner) << ".</p></main></div>";

    html << "<script>" << plotlyScript << "</script>";
    html << "<script>const HSA_DEMO_CHARTS=" << jsonSafe(charts) << ";"
         << "for(const c of HSA_DEMO_CHARTS){Plotly.newPlot(c.id,c.data,c.layout,"
         << "{responsive:true,displaylogo:false});}</script></body></html>";

    std::ofstream stream(outputPath, std::ios::binary | std::ios::trunc);
    if (!stream) {
        return fail<std::filesystem::path>(ErrorCode::InternalError,
                                           "Could not open the demonstration report for writing",
                                           pathText(outputPath));
    }
    stream << html.str();
    if (!stream) {
        return fail<std::filesystem::path>(ErrorCode::InternalError,
                                           "Could not write the demonstration report",
                                           pathText(outputPath));
    }
    return ok(outputPath);
}

} // namespace hsa
