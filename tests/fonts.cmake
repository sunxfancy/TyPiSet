cmake_minimum_required(VERSION 3.28)
file(MAKE_DIRECTORY test-fonts)
function(fetch_noto name family source hash)
  file(DOWNLOAD "https://raw.githubusercontent.com/google/fonts/main/ofl/${family}/${source}.ttf"
       "test-fonts/${name}.ttf" EXPECTED_HASH "SHA256=${hash}" TLS_VERIFY ON)
endfunction()
fetch_noto(NotoSerif notoserif NotoSerif%5Bwdth,wght%5D 4d8e6761424656867019081a1a01336f3cb086982682698714054fc33f782713)
fetch_noto(NotoSerifSC notoserifsc NotoSerifSC%5Bwght%5D 050080d9255a86808f2945bffac582b31ef32bc36411ce29563b4961670c66f9)
fetch_noto(NotoSansArabic notosansarabic NotoSansArabic%5Bwdth,wght%5D 63111b5b2e074dd48cc67692e0a2726d86ee94c1c37fe8598257b7b4e87e869e)
fetch_noto(NotoSansHebrew notosanshebrew NotoSansHebrew%5Bwdth,wght%5D 7ef36a2c3593758cdb622e1bdef4f84523e92fbc3ccc667438dd80ff54c2de88)
fetch_noto(NotoSansDevanagari notosansdevanagari NotoSansDevanagari%5Bwdth,wght%5D 14ec4af41f27482216d1c2229f417ff9b1425e1babb014e57d1d40d03229853e)
fetch_noto(NotoSerifItalic notoserif NotoSerif-Italic%5Bwdth,wght%5D e87acbc6c0efd0d9a20d6a8cbbda2b266c14be3a3a6f5af8ec9d7b2460570ad1)

function(fetch_adobe path name hash)
  file(DOWNLOAD "https://raw.githubusercontent.com/adobe-fonts/${path}/${name}.otf"
       "test-fonts/${name}.otf" EXPECTED_HASH "SHA256=${hash}" TLS_VERIFY ON)
endfunction()
fetch_adobe(source-han-sans/release/SubsetOTF/CN SourceHanSansCN-Regular e2bc8a2e7f37474b774fff8db758681ece40bb6947a90d571bce9dd60671a8e4)
fetch_adobe(source-serif/4.005R/OTF SourceSerif4-Regular edf160d0d584deee8a3bb2c3371b2a7624ca63580fbe02c57c1f4c91e84d8787)
fetch_adobe(source-serif/4.005R/OTF SourceSerif4-It f8062257f4693e438a8e317c9fe2b4393f0d4eed84d897edcbfd733c30a1c1a1)
fetch_adobe(source-serif/4.005R/VAR SourceSerif4Variable-Roman 867b73c6a954a4a64616906d179f94572a748790a1d022ebeeff07f56ea0221a)

# Symbol fallback for the offline paper and book corpus.
file(DOWNLOAD "https://raw.githubusercontent.com/matplotlib/matplotlib/v3.10.0/lib/matplotlib/mpl-data/fonts/ttf/DejaVuSans.ttf"
     "test-fonts/DejaVuSans.ttf"
     EXPECTED_HASH "SHA256=3fdf69cabf06049ea70a00b5919340e2ce1e6d02b0cc3c4b44fb6801bd1e0d22"
     TLS_VERIFY ON)
