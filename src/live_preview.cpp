#include "diagnostic_json.hpp"
#include "path_utf8.hpp"
#include "live_preview.hpp"
#include "preview_page.hpp"
#include <httplib.h>
#include <iostream>
#include <fstream>
#include <unordered_map>
#include <mutex>
#include <stdexcept>

namespace typiset {
namespace {

struct Preview {
    std::string download;
    std::string manifest;
    std::string mapping;
    std::vector<std::string> order;
    std::unordered_map<std::string, std::string> pages;
};

// Assign one persistent URL per occurrence, including identical blank pages.
// Compare exact bytes so a font or drawing change cannot be missed.
Preview split_pages(PreviewDocument document, const Preview& previous, size_t& serial) {
    Preview result;
    auto& layout = document.layout;
    result.download = pdf(layout);
    // Keep coordinates separate from PDF identity. Inserting blank source
    // lines can change every mapping without changing a single PDF byte.
    result.mapping = R"({"text":)" + json_string(document.source) + R"(,"rows":[)";
    for (size_t i = 0; i < layout.pages.size(); ++i) {
        for (const auto& line : layout.pages[i]) {
            if (!line.source_line) {
                continue;
            }
            if (result.mapping.back() == ']') {
                result.mapping += ",";
            }
            result.mapping += "[" + std::to_string(line.source_line) + "," + std::to_string(i) +
                              "," + std::to_string(line.x) + "," + std::to_string(line.y) + "," +
                              std::to_string(line.size) + "]";
        }
    }
    result.mapping += "]}";
    std::unordered_map<std::string_view, std::vector<std::string>> available;
    for (auto it = previous.order.rbegin(); it != previous.order.rend(); ++it) {
        available[previous.pages.at(*it)].push_back(*it);
    }
    auto pages = std::move(layout.pages);
    layout.pages.resize(1);
    const auto width = layout.media.width ? layout.media.width / 1000.0 : layout.target.width;
    const auto height = layout.media.height ? layout.media.height / 1000.0 : layout.target.height;
    result.manifest = R"({"width":)" + std::to_string(width) + R"(,"height":)" +
                      std::to_string(height) + R"(,"ids":[)";
    for (auto& lines : pages) {
        layout.pages.front() = std::move(lines);
        auto bytes = pdf(layout);
        auto found = available.find(bytes);
        std::string id;
        if (found != available.end() && !found->second.empty()) {
            id = found->second.back();
            found->second.pop_back();
        } else {
            id = std::to_string(++serial);
        }
        if (!result.pages.empty()) {
            result.manifest += ",";
        }
        result.order.push_back(id);
        result.manifest += id;
        result.pages.emplace(id, std::move(bytes));
    }
    result.manifest += "]}";
    return result;
}
} // namespace

void serve_preview(const std::vector<std::filesystem::path>& inputs,
                   int port,
                   const std::filesystem::path& directory,
                   const std::function<PreviewDocument()>& render) {
    namespace fs = std::filesystem;
    std::mutex lock;
    Preview preview;
    size_t serial = 0;
    std::string error;
    std::string diagnostic = "null";
    const auto filename = path_utf8(inputs.front().filename());
    unsigned revision = 0;
    std::vector<std::pair<fs::file_time_type, std::uintmax_t>> previous;
    httplib::Server server;
    server.new_task_queue = [] {
        return new httplib::ThreadPool(3, 3, 16);
    };
    server.set_payload_max_length(1024);
    server.set_default_headers({{"Cache-Control", "no-store"},
                                {"X-Frame-Options", "SAMEORIGIN"},
                                {"Cross-Origin-Resource-Policy", "same-origin"},
                                {"X-Content-Type-Options", "nosniff"}});
    const std::string address = "127.0.0.1";
    if (port == 0) {
        port = server.bind_to_any_port(address);
    } else if (!server.bind_to_port(address, port)) {
        port = -1;
    }
    if (port <= 0) {
        throw std::runtime_error("cannot bind local preview port");
    }
    const auto host = address + ":" + std::to_string(port);
    server.set_pre_routing_handler([&](const httplib::Request& req, httplib::Response& res) {
        if (req.get_header_value("Host") != host) {
            res.status = 403;
            return httplib::Server::HandlerResponse::Handled;
        }
        return httplib::Server::HandlerResponse::Unhandled;
    });
    for (const std::string name : {"pdf.min.mjs", "pdf.worker.min.mjs"}) {
        std::ifstream file(directory / "pdfjs" / name, std::ios::binary);
        if (directory.empty() || !file) {
            throw std::runtime_error("missing bundled pdfjs/" + name);
        }
        std::string module(std::istreambuf_iterator<char>{file}, {});
        server.Get("/" + name,
                   [module = std::move(module)](const httplib::Request&, httplib::Response& res) {
                       res.set_content(module, "text/javascript");
                   });
    }
    server.Get("/source", [&](const httplib::Request& req, httplib::Response& res) {
        if (req.get_header_value("X-TyPiSet") != "preview") {
            res.status = 403;
            return;
        }
        std::lock_guard guard(lock);
        res.set_header("X-Version", std::to_string(revision));
        res.set_content(revision ? preview.mapping : "null", "application/json");
    });
    server.Get("/pages", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard guard(lock);
        res.set_header("X-Version", std::to_string(revision));
        res.set_content(revision ? preview.manifest : "[]", "application/json");
    });
    server.Get(R"(/page/([0-9]+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard guard(lock);
        auto it = preview.pages.find(req.matches[1].str());
        if (it == preview.pages.end()) {
            res.status = 404;
            return;
        }
        res.set_content(it->second, "application/pdf");
    });
    server.Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(kPage, "text/html; charset=utf-8");
    });
    // Polling drives compilation only while a preview is open. Serialize access
    // to the incremental cache across tabs and publish only complete PDFs.
    server.Get("/state", [&](const httplib::Request& req, httplib::Response& res) {
        if (req.get_header_value("X-TyPiSet") != "preview") {
            res.status = 403;
            return;
        }
        std::lock_guard guard(lock);
        decltype(previous) current;
        for (const auto& path : inputs) {
            std::error_code ec;
            auto time = fs::last_write_time(path, ec);
            current.emplace_back(time, fs::file_size(path, ec));
        }
        if (current != previous) {
            previous = std::move(current);
            try {
                preview = split_pages(render(), preview, serial);
                ++revision;
                error.clear();
                diagnostic = "null";
            } catch (const Error& failure) {
                auto issue = failure.diagnostic();
                if (issue.location.source.empty() &&
                    (issue.code == ErrorCode::source || issue.code == ErrorCode::syntax ||
                     issue.code == ErrorCode::encoding)) {
                    issue.location.source = filename;
                }
                diagnostic = diagnostic_json(issue);
                error = failure.what();
                std::cerr << "preview: " << error << '\n';
            } catch (const std::exception& failure) {
                diagnostic = diagnostic_json({ErrorCode::internal, failure.what(), {}});
                error = failure.what();
                std::cerr << "preview: " << error << '\n';
            }
        }
        res.set_header("X-Version", std::to_string(revision));
        if (req.get_header_value("Accept") == "application/json") {
            res.set_content(diagnostic, "application/json");
        } else {
            res.set_content(error, "text/plain; charset=utf-8");
        }
    });
    server.Get("/preview.pdf", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard guard(lock);
        if (!revision) {
            res.status = 404;
            return;
        }
        res.set_content(preview.download, "application/pdf");
    });
    std::cout << "http://" << host << "/" << std::endl;
    if (!server.listen_after_bind()) {
        throw std::runtime_error("local preview server stopped");
    }
}
} // namespace typiset
