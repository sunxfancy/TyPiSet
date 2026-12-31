#pragma once
#include <typiset/typiset.hpp>
#include <ostream>

namespace typiset {
inline void html_text(std::ostream& out, std::string_view text) {
    for (char c : text) {
        switch (c) {
        case '&':
            out << "&amp;";
            break;
        case '<':
            out << "&lt;";
            break;
        case '>':
            out << "&gt;";
            break;
        case '"':
            out << "&quot;";
            break;
        default:
            out << c;
        }
    }
}

inline void html_formula(std::ostream& out, const Formula& f) {
    out << "<svg role=\"img\" aria-label=\"";
    html_text(out, f.tex);
    out << "\" viewBox=\"0 " << -f.ascent << ' ' << f.width << ' ' << f.ascent + f.descent
        << "\" width=\"" << f.width / 1000.0 << "em\" data-math=\"";
    html_text(out, f.paths);
    out << "\"></svg>";
}

// The layout stream stores one SOH byte at each inline math position.
inline void
html_inline(std::ostream& out, std::string_view text, const Block& block, size_t& index) {
    for (;;) {
        auto marker = text.find('\1');
        html_text(out, text.substr(0, marker));
        if (marker == text.npos) {
            break;
        }
        if (index < block.formulas.size()) {
            html_formula(out, block.formulas[index++]);
        }
        text.remove_prefix(marker + 1);
    }
}

inline void reading_image(std::ostream& out, const Raster& image) {
    constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    out << "<canvas width=\"" << image.width << "\" height=\"" << image.height << "\" data-rgb=\"";
    unsigned buffer = 0, bits = 0;
    for (unsigned char c : image.rgb) {
        buffer = (buffer << 8) | c;
        bits += 8;
        while (bits >= 6) {
            bits -= 6;
            out << alphabet[(buffer >> bits) & 63];
        }
    }
    out << "\"></canvas>";
}

inline constexpr auto media_script = R"JS(
for (const canvas of document.querySelectorAll('canvas[data-rgb]')) {
    const ctx = canvas.getContext('2d'), bytes = atob(canvas.dataset.rgb);
    const pixels = ctx.createImageData(canvas.width,canvas.height);
    for(let i=0,j=0;i<bytes.length;) {
        for(let c=0;c<3;c++) pixels.data[j++]=bytes.charCodeAt(i++);
        pixels.data[j++]=255;
    }
    ctx.putImageData(pixels,0,0);
    canvas.removeAttribute('data-rgb');
}
for(const svg of document.querySelectorAll('svg[data-math]')) {
    let numbers=[], path='', color='currentColor';
    for (const t of svg.dataset.math.split(/\s+/)) {
        if (Number.isFinite(+t)) {numbers.push(+t); continue;}
        if (t==='rg') color='rgb('+numbers.map(x=>Math.round(255*x)).join(',')+')';
        if (['m','l','c','h'].includes(t)) path+=(t==='h'?'Z':t.toUpperCase())+numbers.join(' ');
        if (t==='f' || t==='f*') {
            const p=document.createElementNS(svg.namespaceURI,'path');
            p.setAttribute('transform','scale(1,-1)');
            p.setAttribute('fill',color);
            p.setAttribute('d',path);
            svg.append(p);
            path='';
        }
        numbers=[];
    }
}
)JS";
} // namespace typiset
