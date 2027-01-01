#include "live_preview.hpp"
#include <httplib.h>
#include <iostream>
#include <mutex>
#include <stdexcept>

namespace typiset {
namespace {
constexpr auto kPage = R"HTML(<!doctype html>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TyPiSet · Live preview</title>
<style>
body{margin:0;display:flex;flex-direction:column;height:100vh;background:#eef1f4;color:#18334a;font:15px system-ui}
header{display:flex;padding:14px 20px;align-items:center;gap:20px;background:white}
strong{font:700 23px Georgia,serif} a{margin-left:auto;color:#075e65}
output{color:#11685c;white-space:pre-wrap;overflow-wrap:anywhere;max-height:25vh;overflow:auto}
output.error{color:#a23120} iframe{border:0;flex:1}
</style>
<header><strong>TyPiSet</strong><output>Building…</output>
<a hidden download="preview.pdf" href="/preview.pdf">Download PDF</a></header>
<iframe title="Document preview"></iframe>
<script>
const statusLine = document.querySelector('output');
let shown;
async function refresh() {
  try {
    const response = await fetch('/state', {headers:{'X-TyPiSet':'preview'}});
    if (!response.ok) throw new Error();
    const version = response.headers.get('X-Version');
    const error = await response.text();
    if (version && version !== '0' && version !== shown) {
      document.querySelector('iframe').src = '/preview.pdf?v=' + version;
      document.querySelector('a').hidden = false;
      shown = version;
    }
    statusLine.className = error ? 'error' : '';
    statusLine.textContent = error || 'Live · revision ' + version;
  } catch {
    statusLine.className = 'error';
    statusLine.textContent = 'Disconnected · retrying…';
  }
  setTimeout(refresh, 250);
}
refresh();
</script>)HTML";
}

void serve_preview(const std::vector<std::filesystem::path>& inputs,
                   int port,
                   const std::function<std::string()>& render) {
    namespace fs = std::filesystem;
    std::mutex lock;
    std::string pdf_bytes;
    std::string error;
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
                pdf_bytes = render();
                ++revision;
                error.clear();
            } catch (const std::exception& failure) {
                error = failure.what();
                std::cerr << "preview: " << error << '\n';
            }
        }
        res.set_header("X-Version", std::to_string(revision));
        res.set_content(error, "text/plain; charset=utf-8");
    });
    server.Get("/preview.pdf", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard guard(lock);
        if (!revision) {
            res.status = 404;
            return;
        }
        res.set_content(pdf_bytes, "application/pdf");
    });
    std::cout << "http://" << host << "/" << std::endl;
    if (!server.listen_after_bind()) {
        throw std::runtime_error("local preview server stopped");
    }
}
} // namespace typiset
