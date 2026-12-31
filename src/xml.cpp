#include <typiset/error.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <typiset/typiset.hpp>

namespace typiset {
namespace {
void append_escaped(std::string& out, std::string_view text, bool attribute) {
    for (char c : text) {
        switch (c) {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        case '"':
            if (attribute) {
                out += "&quot;";
            } else {
                out += c;
            }
            break;
        default:
            out += c;
            break;
        }
    }
}

void append_indent(std::string& out, int depth) {
    out.append(static_cast<size_t>(depth) * 2, ' ');
}

void write_open(std::string& out, const XmlNode& node) {
    out += '<';
    out += node.tag;
    for (const auto& [name, value] : node.attributes) {
        out += ' ';
        out += name;
        out += "=\"";
        append_escaped(out, value, true);
        out += '"';
    }
}

void write_node(std::string& out, const DocumentIR& ir, NodeId id, int depth) {
    if (id >= ir.nodes.size()) {
        throw Error(ErrorCode::ir, "xml dump node outside document");
    }
    const auto& node = ir.nodes[id];
    append_indent(out, depth);
    write_open(out, node);
    if (node.children.empty()) {
        if (node.text.empty()) {
            out += "/>\n";
            return;
        }
        out += '>';
        append_escaped(out, node.text, false);
        out += "</";
        out += node.tag;
        out += ">\n";
        return;
    }
    out += ">\n";
    if (!node.text.empty()) {
        append_indent(out, depth + 1);
        append_escaped(out, node.text, false);
        out += '\n';
    }
    for (auto child : node.children) {
        write_node(out, ir, child, depth + 1);
    }
    append_indent(out, depth);
    out += "</";
    out += node.tag;
    out += ">\n";
}
} // namespace

std::string dump_xml(const DocumentIR& ir) {
    if (ir.nodes.empty()) {
        throw Error(ErrorCode::ir, "xml dump requires a document root");
    }
    std::string out;
    write_node(out, ir, 0, 0);
    return out;
}
} // namespace typiset
