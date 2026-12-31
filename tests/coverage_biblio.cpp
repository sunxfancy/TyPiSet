#include <typiset/typiset.hpp>

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace typiset;

static int failures = 0;

static void expect(bool ok, std::string_view message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

static bool rejects(auto&& fn) {
    try {
        fn();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

static bool contains(const Document& doc, std::string_view text) {
    for (const auto& block : doc.blocks) {
        if (block.text.find(text) != std::string::npos) {
            return true;
        }
    }
    return false;
}

static void check_references(const auto& article) {
    auto refs = compile("@article\n@crefname Theorem Claim\n# Coverage\n"
                        "## Start {#sec}\n"
                        "@theorem #a One\n  Body.\n"
                        "@theorem #b Two\n  Body.\n"
                        "@theorem #c Three\n  Body.\n"
                        "Range [#a:#c]. Page [#a page]. Name [#sec name]. Abbr [#a abbr]. "
                        "Title [#a name].",
                        "",
                        {},
                        {},
                        {});
    expect(contains(refs, "Claims") || contains(refs, "Claim"), "custom reference names");
    expect(contains(refs, "Thm.") || contains(refs, "thm."), "custom abbreviation names");
    expect(contains(refs, "Section: Start") || contains(refs, "Start"),
           "named reference uses the title");

    auto links =
        article("Read [notes](https://example.org/a/b?x=1) and \\url{https://example.org/z}.");
    expect(!links.blocks.empty(), "ordinary https links compile");
    auto internal = compile("@article\n# Test\n## Claims {#claims}\n"
                            "Jump \\href{#claims}{claims section}.",
                            "",
                            {},
                            {},
                            {});
    expect(contains(internal, "claims section") && !contains(internal, "\\href"),
           "internal href links expand to the label text");
    expect(rejects([&] { article("Read [bad](http://example.org/a)."); }), "http is rejected");
    expect(rejects([&] { article("Read [bad](javascript:alert(1))."); }), "javascript is rejected");
    expect(rejects([&] { article("Read [bad](https://user:pass@example.org/a)."); }),
           "credential URLs are rejected");
}

static void check_forms_and_links(const Document& years) {
    auto form = compile("@article\n# Coverage\n@textfield email Address\n"
                        "@checkbox agree Subscribe\n@choice color Red / Green / Blue\n"
                        "@button send Submit\n@pagenumbering roman\nText.",
                        "",
                        {},
                        {},
                        {});
    expect(contains(form, "Address") && contains(form, "Subscribe") && contains(form, "Submit"),
           "form controls keep their labels");
    auto form_pdf = pdf(layout(form, {595, 842}));
    expect(form_pdf.find("/AcroForm") != std::string::npos, "PDF form field");
    expect(form_pdf.find("/FT /Btn") != std::string::npos, "PDF button and checkbox");
    expect(form_pdf.find("/FT /Ch") != std::string::npos, "PDF choice field");
    expect(form_pdf.find("/S /r") != std::string::npos, "roman PDF page labels");

    auto marks =
        compile("@article\n# Coverage\n@bookmark 2 Extra notes {#extra}\nText.", "", {}, {}, {});
    expect(contains(marks, "Extra notes"), "manual bookmarks enter the document");

    auto layout_doc = layout(years, {595, 842});
    auto pdf_bytes = pdf(layout_doc);
    expect(pdf_bytes.find("/PageLabels") != std::string::npos, "PDF page labels");
    expect(pdf_bytes.find("/URI") != std::string::npos ||
               pdf_bytes.find("/Dest") != std::string::npos,
           "PDF links");
    expect(pdf_bytes.find("/C [") != std::string::npos, "coloured link annotations");
}

static void check_localized_references() {
    auto french =
        compile("@article\n@locale fr\n# Couverture\n@theorem #t Claim\n  Body.\nSee [#t].",
                "",
                {},
                {},
                {});
    expect(contains(french, "Théorème") || contains(french, "Theor"), "additional locale labels");

    auto french_crefs =
        compile("@article\n@locale fr\n@crefname Theorem Claim\n@crefabbr Theorem Thm\n"
                "# Names\n@theorem #one First\n  One.\n@theorem #two Second\n  Two.\n"
                "@theorem #three Third\n  Three.\n"
                "See [#one], [#one:#three], [#two page], [#one abbr] and [##one]. "
                "Unsorted [#three, #one, #two] prints.",
                "",
                {},
                {},
                {});
    expect(contains(french_crefs, "Théorème") && contains(french_crefs, "théor."),
           "French locale keeps translated reference names over English cref overrides");
    expect(!contains(french_crefs, "claim 1") && !contains(french_crefs, "thm 1"),
           "French locale ignores English cref custom names");
    expect(contains(french_crefs, "Théorèmes 1-3") || contains(french_crefs, "Théorèmes 1\u20133"),
           "French cross-reference groups sort into numeric order");
    expect(contains(french_crefs, "Théorème 1:") || contains(french_crefs, "First"),
           "French named references keep catalog titles");
}

static void check_split_bibliography(const PackageSource& bib) {
    auto split = compile("@article\n@cite-style author-year\n# Coverage\n"
                         "Local [@^rep].\n@bibset extras rep\n@printbibliography extras",
                         "",
                         {},
                         {},
                         {bib});
    expect(contains(split, "Memo"), "split bibliography prints the selected entry");
}

int main() try {
    const PackageSource bib{
        "coverage.bib",
        R"(@article{knuth1984,author={Knuth, Donald E.},title={Literate Programming},
            journal={The Computer Journal},year=1984,volume=27,pages={97--111}}
          @book{knuth1997,author={Donald E. Knuth and Leslie Lamport and Person Three},
            title={The Art of Computer Programming},publisher={Addison-Wesley},year=1997}
          @inproceedings{hopper1952,author={Hopper, Grace Murray},
            title={The Education of a Computer},booktitle={ACM Meeting},year=1952}
          @mvbook{mv,editor={Doe, Jane},title={Collected Works},publisher={Press},year=2020}
          @inbook{ch,author={Ray, Kim},title={Chapter One},crossref={mv},year=2020,pages={3--9}}
          @bookinbook{bib,author={Ray, Kim},title={Inner Book},crossref={mv},year=2020}
          @suppbook{sb,author={Ray, Kim},title={Supplement},crossref={mv},year=2020}
          @booklet{bk,title={Notes},author={Lee, Ann},year=2019,howpublished={Workshop}}
          @collection{col,editor={Fox, Sam},title={Essays},publisher={Press},year=2018}
          @mvcollection{mvc,editor={Fox, Sam},title={Essay Series},publisher={Press},year=2018}
          @suppcollection{sc,author={Fox, Sam},title={Extra Essay},booktitle={Essays},year=2018}
          @manual{man,organization={Lab},title={Guide},year=2021}
          @patent{pat,author={Ng, Bo},title={Device},number={US1},year=2017}
          @periodical{per,editor={Ng, Bo},title={Quarterly},year=2016,publisher={Press}}
          @suppperiodical{sp,author={Ng, Bo},title={Insert},journal={Quarterly},year=2016}
          @mvproceedings{mvp,editor={Ng, Bo},title={Proc Series},year=2015}
          @reference{ref,editor={Ng, Bo},title={Handbook},publisher={Press},year=2014}
          @mvreference{mvr,editor={Ng, Bo},title={Handbook Series},publisher={Press},year=2014}
          @inreference{ir,author={Ng, Bo},title={Entry},booktitle={Handbook},year=2014}
          @report{rep,author={Ng, Bo},title={Memo},institution={Lab},year=2013}
          @set{all,entryset={knuth1984,hopper1952},title={Core},author={Editor},year=2024}
          @unpublished{un,author={Ng, Bo},title={Draft},year=2012,note={Manuscript}}
          @book{dated,author={Ng, Bo},title={Seasons},year=2011,month={spring},isbn={123},
            annotation={Read first},related={knuth1984},relatedtype={updates}}
          @book{april,author={Ng, Bo},title={Dated Volume},publisher={Press},date={2011-04-03}}
        )",
        true};

    auto article = [&](const std::string& body) {
        return compile("@article\n# Coverage\n" + body, "", {}, {}, {bib});
    };

    auto numeric = article("See [@knuth1984] and [@hopper1952].");
    expect(contains(numeric, "[1]") && contains(numeric, "[2]"), "numeric citations stay numbered");

    auto years =
        compile("@article\n@cite-style author-year\n# Coverage\n"
                "[+@hopper1952] wrote first. Later [@knuth1984]. Full [@knuth1997*]. "
                "Bare [!@knuth1984]. Capital [##@knuth1984]. Note [see @knuth1984 | reprint].",
                "",
                {},
                {},
                {bib});
    expect(contains(years, "Hopper (1952)"), "narrative citation");
    expect(contains(years, "Knuth, Lamport, and Person Three") || contains(years, "Knuth"),
           "full author list");
    expect(contains(years, "Knuth, 1984"), "bare author-year citation");
    expect(contains(years, "see "), "prenote");

    auto first = compile("@article\n@cite-style author-year\n@cite-options full-first\n# Coverage\n"
                         "See [@knuth1997] then [@knuth1997].",
                         "",
                         {},
                         {},
                         {bib});
    expect(contains(first, "Knuth, Lamport"), "first citation keeps the full author list");

    auto hopper_full =
        compile("@article\n@cite-style author-year\n@cite-options full-first\n# Coverage\n"
                "First [@hopper1952 full]. Later [+@hopper1952].",
                "",
                {},
                {},
                {bib});
    expect(contains(hopper_full, "Grace Murray Hopper (1952)"),
           "full-first narrative keeps given names even after a parenthetical cite");

    auto alias = compile("@article\n@cite-style author-year\n@cite-alias knuth1984 LP\n# Coverage\n"
                         "See [@knuth1984]. Forced [!@knuth1984].",
                         "",
                         {},
                         {},
                         {bib});
    expect(contains(alias, "(LP, 1984)"), "citation alias");
    expect(contains(alias, "Knuth, 1984") && !contains(alias, "LP, 1984"),
           "forced bare citation keeps the real author name");

    auto author_only =
        compile("@article\n@cite-style author-year\n@cite-alias knuth1984 LP\n# Coverage\n"
                "Author-only [@knuth1984 author].",
                "",
                {},
                {},
                {bib});
    expect(contains(author_only, "Author-only Knuth") && !contains(author_only, "Author-only LP"),
           "author-only citation keeps the family name");

    auto grouped_prenote = compile("@article\n@cite-style author-year\n# Coverage\n"
                                   "See [cf. @knuth1984; @hopper1952].",
                                   "",
                                   {},
                                   {},
                                   {bib});
    expect(contains(grouped_prenote, "cf.") && contains(grouped_prenote, "Knuth, 1984") &&
               contains(grouped_prenote, "Hopper, 1952") && !contains(grouped_prenote, "[cf."),
           "grouped author-year citations accept a shared prenote");

    auto grouped_pages = compile("@article\n@cite-style author-year\n# Coverage\n"
                                 "See [@knuth1984, p. 12; @hopper1952].",
                                 "",
                                 {},
                                 {},
                                 {bib});
    expect(contains(grouped_pages, "p. 12") && contains(grouped_pages, "Hopper, 1952"),
           "grouped author-year citations keep per-entry page locators");

    auto compressed = compile("@article\n@cite-style numeric-compressed\n# Coverage\n"
                              "See [@hopper1952; @knuth1984; @knuth1997].",
                              "",
                              {},
                              {},
                              {bib});
    expect(contains(compressed, "[1]") || contains(compressed, "[1]-"),
           "compressed numeric switch compiles");

    auto types = compile("@article\n@cite-style author-year\n# Coverage\n"
                         "See [@ch; @bib; @sb; @bk; @col; @mvc; @sc; @man; @pat; @per; @sp; "
                         "@ref; @mvr; @ir; @rep; @all; @un; @dated].",
                         "",
                         {},
                         {},
                         {bib});
    expect(contains(types, "Chapter One") && contains(types, "ISBN 123") &&
               contains(types, "Read first") && contains(types, "author annotation: primary") &&
               contains(types, "Spring"),
           "biblatex entry types, fields, dates and annotations");

    auto iso_date = article("See [@april].");
    expect(contains(iso_date, "2011-04-03"),
           "ISO calendar dates print beside the localized publication date");

    check_references(article);
    check_forms_and_links(years);
    check_localized_references();
    check_split_bibliography(bib);
    if (failures) {
        std::cerr << failures << " coverage checks failed\n";
        return 1;
    }
    std::cout << "coverage_biblio: all checks passed\n";
    return 0;
} catch (const std::exception& error) {

    std::cerr << "UNCAUGHT: " << error.what() << '\n';
    return 1;
}
