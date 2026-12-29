#include <iomanip>
#include <locale>
#include <sstream>
#include <typiset/typiset.hpp>
namespace typiset {
std::string pdf(const Layout &doc) {
  using std::to_string;
  std::vector<std::string> objects = {
      "<< /Type /Catalog /Pages 2 0 R >>",
      "",
      "<< /Type /Font /Subtype /Type1 /BaseFont /Courier >>",
      "<< /Type /Font /Subtype /Type1 /BaseFont /Times-Roman /Encoding "
      "/WinAnsiEncoding >>",
      "<< /Type /Font /Subtype /Type1 /BaseFont /Times-Bold /Encoding "
      "/WinAnsiEncoding >>",
      "<< /Type /Font /Subtype /Type1 /BaseFont /Times-Italic /Encoding "
      "/WinAnsiEncoding >>"};
  std::string kids;
  for (auto &page : doc.pages) {
    auto id = objects.size() + 1;
    kids += to_string(id) + " 0 R ";
    objects.push_back("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " +
                      to_string(doc.target.width) + " " +
                      to_string(doc.target.height) +
                      "] /Resources << /Font << /F 3 0 R /R 4 0 R /B 5 0 R /I "
                      "6 0 R >> >> /Contents " +
                      to_string(id + 1) + " 0 R >>");
    std::string stream;
    for (auto &line : page) {
      static constexpr const char *names[] = {"F", "R", "B", "I"};
      stream += "BT /";
      stream += names[static_cast<int>(line.face)];
      stream += " " + to_string(line.size) + " Tf ";
      if (line.face != Face::mono) {
        std::ostringstream tw;
        tw.imbue(std::locale::classic());
        tw << std::fixed << std::setprecision(4) << line.spacing << " Tw ";
        stream += tw.str();
      }
      stream += to_string(line.x) + " " +
                to_string(doc.target.height - line.y) + " Td (";
      for (char c : line.text) {
        if (c == '(' || c == ')' || c == '\\')
          stream += '\\';
        stream += c;
      }
      stream += ") Tj ET\n";
    }
    objects.push_back("<< /Length " + to_string(stream.size()) +
                      " >>\nstream\n" + stream + "endstream");
  }
  objects[1] = "<< /Type /Pages /Kids [" + kids + "] /Count " +
               to_string(doc.pages.size()) + " >>";
  std::string bytes = "%PDF-1.4\n";
  std::ostringstream xref;
  xref.imbue(std::locale::classic());
  xref << "xref\n0 " << objects.size() + 1 << "\n0000000000 65535 f \n";
  size_t id = 0;
  for (auto &obj : objects) {
    xref << std::setw(10) << std::setfill('0') << bytes.size() << " 00000 n \n";
    bytes += to_string(++id) + " 0 obj\n" + obj + "\nendobj\n";
  }
  return bytes + xref.str() + "trailer\n<< /Size " +
         to_string(objects.size() + 1) + " /Root 1 0 R >>\nstartxref\n" +
         to_string(bytes.size()) + "\n%%EOF\n";
}
} // namespace typiset
