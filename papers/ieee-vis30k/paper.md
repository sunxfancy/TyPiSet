@import figures
@import tables
@article

# VIS30K: A Collection of Figures and Tables from IEEE Visualization Conference Publications
@running-left SUBMITTED TO IEEE TRANSACTIONS ON VISUALIZATION AND COMPUTER GRAPHICS
@author Jian Chen
@affiliation The Ohio State University, USA
@affiliation chen.8028@osu.edu
@author Meng Ling
@affiliation The Ohio State University, USA
@affiliation ling.253@osu.edu
@author Rui Li
@affiliation The Ohio State University, USA
@affiliation li.8950@osu.edu
@author Petra Isenberg
@affiliation Inria, France
@affiliation petra.isenberg@inria.fr
@author Tobias Isenberg
@affiliation Inria, France
@affiliation tobias.isenberg@inria.fr
@author Michael Sedlmair
@affiliation University of Stuttgart, Germany
@affiliation michael.sedlmair@visus.uni-stuttgart.de
@author Torsten Möller
@affiliation University of Vienna, Austria
@affiliation torsten.moeller@univie.ac.at
@author Robert S. Laramee
@affiliation University of Nottingham, UK
@affiliation robert.laramee@nottingham.ac.uk
@author Han-Wei Shen
@affiliation The Ohio State University, USA
@affiliation shen.94@osu.edu
@author Katharina Wünsche
@affiliation University of Vienna, Austria
@affiliation katharina.wuensche@univie.ac.at
@author Qiru Wang
@affiliation University of Nottingham, UK
@affiliation qiru.wang@nottingham.ac.uk
@abstract We present the VIS30K dataset, a collection of 29,689 images that represents 30 years of figures and tables from each track of the IEEE Visualization conference series (Vis, SciVis, InfoVis, VAST). VIS30K's comprehensive coverage of the scientific literature in visualization not only reflects the progress of the field but also enables researchers to study the evolution of the state-of-the-art and to find relevant work based on graphical content. We describe the dataset and our semi-automatic collection process, which couples convolutional neural networks (CNN) with curation. Extracting figures and tables semi-automatically allows us to verify that no images are overlooked or extracted erroneously. To improve quality further, we engaged in a peer-search process for high-quality figures from early IEEE Visualization papers. With the resulting data, we also contribute VISImageNavigator (VIN, visimagenavigator.github.io), a web-based tool that facilitates searching and exploring VIS30K by author names, paper keywords, title and abstract, and years.
@keywords Visualization, IEEE VIS, InfoVis, SciVis, VAST, dataset, bibliometrics, images, figures, tables

## Introduction {#sec-introduction}

Visualization is a discipline that inherently relies on images and videos to explain and showcase its research. Images are thus an essential component of scientific publications in our field. They facilitate comprehension of complex scientific concepts [@firat2018towards; @strobelt2009document] and enable authors to refer to their proposed visualization solutions, alternatives, and competing approaches or to graphically explain algorithms, techniques, workflows, and study results.

Browsing a domain's images can reveal temporal trends and common practices.

It facilitates the comparison of sub-disciplines [@lee2017viziometrics]. Although figures are ubiquitous in visualization publications, they are embedded in PDFs and

remain largely inaccessible via scholarly search tools such as digital libraries, Google Scholar, CiteSeerX, or MS Academic Search.

The primary goal of our work—similar to that of past work on IEEE VIS papers [@isenberg2016vispubdata], keywords [@isenberg2016visualization], or EuroVis papers [@Smith:2020:IEP]—is to extend the corpora of data we can use for studies of the visualization field.

Our primary contribution is a dataset we call VIS30K ([#wide-fig-vis30k-timeline]). It contains images and tables from 30 years (1990–2019) of the IEEE VIS conference, spanning all tracks: Vis, InfoVis, SciVis, and VAST. IEEE VIS is the longest-running and largest conference focusing on visualization and its images reflect the evolution of the field. Our primary data sources include IEEE Xplore, conference CDs, and hard copies of the conference proceedings from which we obtain the images in their best possible quality.

In addition to images, we include tables as special form of data organization that can be

informative to the community.

Our dataset can serve many purposes. It enables researchers to study the visual evolution of the field from an objective, image-centric point of view. It assists teaching about visualization by providing fast visual access to refereed research images and contributions. It also can serve as a data source for researchers in other fields such as computer vision or machine learning. And, finally, it supports visualization researchers when browsing and discovering new work.

Collecting these figures and tables was challenging. We optimized data quality with a hybrid solution.

We first extracted figures via convolutional neural networks (CNNs), followed by expert curation. This way we ensure reliable data (i.e., completeness and image locations/dimensions), while at the same time requiring a manageable amount of manual cleaning and verification.

Our secondary contribution is a web-based tool, VISImageNavigator (VIN, visimagenavigator.github.io (https://visimagenavigator.github.io/)), that allows people to search and explore our dataset. We cross-link VIN to the metadata of KeyVis [@isenberg2016visualization] and VisPubData [@isenberg2016vispubdata] and their detailed bibliometric metadata. This metadata associated to papers, and thus all images, allows us to support searching using text-based queries.

@figure #wide-fig-vis30k-timeline A timeline of selected images from all 30 years (1990—2019) of IEEE Visualization conference showing diverse and trending research work. Best viewed electronically, zoomed in.
  figures/wide-fig-vis30k-timeline.png | width=100% | caption=bottom

## Related Work {#sec-relatedwork}

Previous work from three areas inspired our own. The first surveys past work and offers visual access to past publications. A second group collects and analyzes metadata derived from visualization research papers. The third group relates to the CNN-based extraction algorithms we employed for our data extraction.

<b>Visual Collections of Visualization Research.</b>

We are not the first to attempt a visual overview of the visualization field. Yet past work generally focuses on specific subareas of the research, each of which provides an overview of work on the subtopic rather than a comprehensive and browsable image database.

For instance, some work has focused on providing references and representative images of specific data or layout techniques: Schulz's 300 tree-layout methods [@schulz2011treevis], Kucher and Kerren's more than 470 text visualizations [@Kucher2015], Aigner et al.'s over 100 temporal data visualizations [@Aigner2011], and Kehrer and Hauser's multivariate and multifaced data of more than 160 images [@Kehrer2013a]. Others examine specific visualization applications, e.g., Kerren et al.'s biological data [@Kerren2017a], Kucher et al.'s sentiment analysis [@Kucher2018a], Chatzimparmpas and Jusufi's trustworthy machine learning [@Chatzimparmpas2020], and Diehl et al.'s VisGuides [@Diehl2018] on advice and recommendations on visual design. In contrast to these focused perspectives, VIS30K provides a broader coverage of all 30 years of IEEE VIS. Our downloadable dataset comprises all the images contained in each paper, rather than just a few samples per publication or approach.

The work most closely related to ours is Deng et al.'s VisImages collection of IEEE InfoVis and IEEE VAST images [@Deng:2020:VLH] and Zeng et al.'s VISstory [@dong2019vistory]. Both sets of authors plan to release their datasets but only provide a subset of our data. VISstory only covers data from 2009–2018, while VisImages does not include IEEE Vis and SciVis paper images. Our work also differs in its approach to quality control. We rely on expert input to check the capture of all images, while VisImages uses crowd-sourcing. VISstory only tests a subset of images for quality. Similar to these tools, we provide a web-based tool to explore the image data although focus on different aspects.

VisImages categorizes image content in addition to metadata and VISstory focuses on a paper rather than image-centered views where each paper is encoded as a ring with sectors standing for individual images.

<b>Meta-Analysis of Visualization Publications.</b> Another direction of research centers on meta-analyses of the visualization field, without focusing on visual content. Lam et al. [@lam2011empirical], e.g., established seven empirical evaluation scenarios by analyzing 850 papers appearing in the `information visualization' subcommunity of IEEE VIS.

Isenberg et al. [@isenberg2013systematic] later extended this historical analysis of evaluation practices to all tracks of IEEE VIS in a systematic review of 581 papers.

Isenberg et al. [@isenberg2016visualization] further collected IEEE VIS paper keywords to derive visualization topics from a metadata collection of IEEE VIS publications [@isenberg2016vispubdata]. We make use of metadata from this collection in our work to gather paper PDFs prior to automatic extraction.

Conceptually, our new VIS30K extends this line of work by

leveraging new image-based extraction methods [@ling2020deeppapercomposer] and search tools to make the figure and table data accessible.

<b>CNN-based Extraction Algorithms.</b> Using data-driven CNN algorithms to train classifiers to extract figures and tables is becoming increasingly popular [@paliwal2019tablenet; @siegel2016figureseer; @clark2016pdffigures].

Current approaches to fine-grained recognition involve

the important

step of preparing the annotated training data with ground-truth labeling prior to training a model for prediction. Problems in this area have inspired research in three major directions.

The first is crowdsourcing to annotate the document manually [@siegel2016figureseer]. We did not use this solution for two reasons. First, cleaning noisy crowdsourced annotations is time-consuming in itself and also needs effective quality control [@siegel2018extracting]. Second, crowdsourcing lacks flexibility: often we must know in advance if we are to extract figures, equations, texts, tables or all of these.

It may not be realistic to determine complete categories in advance.

Another solution is to mine information from an XML schema [@clark2016pdffigures; @lopez2009grobid] or from LaTeX [@siegel2018extracting] or PDF [@li2019figure] syntax. We could not use this

approach since early IEEE VIS PDF papers are

lack corresponding LaTeX or XML source files. The most popular figure-extraction algorithms rely on manually defined rules and assumptions.

These techniques are typically successful for the particular type of figure for which these rules are followed, but suffer from the classical problem with rule-based approaches: when rules are broken, the algorithm fails. For example, an intuitively reasonable rule is to assume captions always exist. An algorithm can locate a figure by searching for caption terms such as <i>Fig.</i> and <i>Table</i> [@clark2016pdffigures; @li2019figure]. However, about $2\%$ of our VIS30K images do not satisfy this assumption and thus can cause the extraction algorithm to fail. Choudhury et al.'s algorithm [@ray2015automatic] focuses on specific figure types, such as line charts and scatter plots, while our goal is to extract a comprehensive collection of figures and tables. For these reasons, annotated ground-truth data are not publicly available for automatic figure and table extraction.

@figure #wide-fig-allYearsCount We extracted 29,689 images (26,776 figures, 2,913 tables) from the 2,916 IEEE Visualization conference papers, spanning 30 years (Vis: 13,509; SciVis: 3,232; InfoVis: 7,834; VAST: 5,114). Numbers for the joint conference are depicted as wide pale gray bars. The individual tracks are overlaid on top. On average, Vis/SciVis has more images per paper page than InfoVis and VAST.
  figures/wide-fig-allYearsCount.png | width=100% | caption=bottom

## Dataset Description {#sec-dataset}

We now describe the data format and information stored for each figure and table in our database and the decisions we made concerning the figure extraction task. But we start by defining the terms we use throughout the remainder of the paper.

### Terms

<b>IEEE VIS.</b> Over its history, IEEE VIS has undergone a number of name changes ( [#wide-fig-allYearsCount]). It started out in 1990 as IEEE Visualization (Vis), then added IEEE InfoVis in 1995 followed by IEEE VAST in 2006. In 2008–2012, all three venues were jointly called IEEE VisWeek, and since 2013 the blanket name IEEE VIS has been used. From 2013 onward, the IEEE Vis ceased to exist, replaced by the IEEE Scientific Visualization (SciVis) conference. Here we use VIS to refer to all four venues: Vis, InfoVis, VAST, and SciVis, for the entire time period covered by our dataset.

<b>Figures and Tables.</b> We refer to a <i>figure</i> as a container for graphical representations. These representations can be images, screenshots of visualization techniques, user interfaces, photos, diagrams, and others. We classify algorithms, pseudocode, and equations as textual content and thus do not include them in VIN. Including these additions is left as future work.

A <i>table</i> is a row-column representation of relations among related data concepts or categories [@hurst2006towards], usually composed of cells [@khusro2015methods; @long2005model].

### Image Data Collection

We collected 29,689 images (26,776 figures and 2,913 tables

from 2,916 conference and journal

publications of the IEEE VIS conference from 1990 to 2019 ([#wide-fig-allYearsCount]).

Our collection also includes case studies and late-breaking results from earlier years as they are included in the digital library. We do not include the more recent short papers as only 3 years of data are available. We also exclude posters as they do not appear consistently in the IEEE Xplore digital library, our primary data source for the paper PDFs.

We include tables as a separate category alongside figures as we consider them, unlike unstructured text, as a form of structured and visual data representation that might be useful to analyze. Not only the visual layout of tables may be interesting, but also, more importantly, the relative frequency of tables in published research results and the amount of space tables occupy in papers. Data stored in tables can be further extracted and cross-linked into a knowledge base. Tables can be filtered out for other use cases such as searching for related work or searching for images for teaching.

@panels #wide-fig-compositionComplexity The use of figures and tables shows great variation. Here, we place subfigures side-by-side for comparison to present different techniques, as in (a). Subfigures may not have subcaptions (b). They can be embedded (c) or contain tabular views of different parameter choices (d). Figure captions sometimes appear inside the figure's rectangular bounding box (e). Tables often contain visual separators, but the content can be hierarchical and can contain figures (f) or use table lenses (g). These variations lead us to retain composite figures and tables in our data cohort to preserve the functional values of these paper elements. All images (c) IEEE, used with permission.
  figures/complexity1.pdf | #fig-complexity-a Side-by-side technique comparison
  figures/complexity2a.png | #fig-complexity-b Subfigures without subcaptions
  figures/complexity3.pdf | #fig-complexity-c Embedded subfigures
  figures/complexity4.pdf | #fig-complexity-d Parameter choices
  figures/complexity5.pdf | #fig-complexity-e Caption inside the figure
  figures/complexity6.pdf | #fig-complexity-f Hierarchical table with figures
  figures/complexity7.pdf | #fig-complexity-g Table lens

### Choosing Figures and Tables

Scholarly articles are often structured based on a template and are properly referenced, yet authors use varying approaches to generate figures and tables and to embed them in their papers ([#wide-fig-compositionComplexity]).

These varying practices required us to make decisions about which types of visual representations to include and exclude in our database:

<b>High Variation in Composition of Figures and Tables.</b> Authors often treat <i>algorithms</i>, <i>pseudocode</i>, and <i>tables</i> as figures with figure numbers.

In our data collection, we separated <i>algorithms</i> and <i>pseudocode</i> from <i>figures</i> and tagged <i>tables</i> and <i>figures</i> separately. While both pseudocode and algorithms are important scientific content in papers, they generally consist of text and are not the forms of visual data representations we target with VIS30K.

Occasionally, authors placed figures and tables wrapped within the text flow without captions or figure/table numbers. We collected such figures and tables nonetheless but excluded small, often repetitive word-scale visualizations and word-scale graphics such as those in Blascheck et al.'s work [@Blascheck:2019:GVS].

In our dataset, we list tables that contain primarily text but sometimes also small inline images (e.g., [#wide-fig-compositionComplexity](f)) as tables. We include other column-row representations such as heatmap matrices and table lenses (e.g., [#wide-fig-compositionComplexity](g)) that use a primarily graphical encoding as figures.

<b>Handling of Subfigures and Subcaptions.</b> A figure can be composed of multiple images or be a combination of images and text. Such <i>composite figures</i> are common in visualization papers (e.g., [#wide-fig-compositionComplexity]). We initially hope to dissemble these composite figures into subfigures, but ultimately choose not to due to their variable degree of separability. Composite figures, e.g., are used to report related sets of design results ([#wide-fig-compositionComplexity](a)). They sometimes do not have subcaptions ([#wide-fig-compositionComplexity](b)). In other cases, the subfigure indices just label different views of the same data (e.g., (b) is a magnified view of (a)) and are monolithic (e.g., [#wide-fig-compositionComplexity](c)). Composite figures also sometimes place subfigures side-by-side to compare techniques or parameters ([#wide-fig-compositionComplexity](d)). Separating these subfigures would defeat the functional value of these figure compositions.

Composite figures can contain subcaptions that are explicitly associated with subfigures through spatial proximity (e.g., [#wide-fig-compositionComplexity](a)). Subfigures and subcaptions in the same composite figure often have similar content.

Subcaptions can contain a few lines (like our own [#wide-fig-compositionComplexity]), a brief term, or merely an index (e.g., (a)–(g) as in [#wide-fig-compositionComplexity](a)). Because we maintain composite figures and do not split them into subfigures, we have no choice but to include subcaptions in our collection—even though we did remove the main caption of the figures, except when the caption was inside the figure's bounding box ([#wide-fig-compositionComplexity](e)). We also retained the markers of index-only subcaptions to help viewers to identify the subdivision of composite figures.

<b>Low Quality and Noisy Figures.</b> Images in IEEE Xplore papers from 2001 onward generally have excellent visual quality. However, we found errors and many unclear figures in earlier papers. We sought to correct these in our data to provide a more reliable source for IEEE VIS publication figures. In particular, images from papers from 2000 and earlier often are of low quality. We replaced images from these early years with better versions when the paper copy in the ACM DL had better quality, when we could find it on the conference CD or proceedings, or when we found a better (author) copy online.

Papers published in 1995 or earlier often have color-plate pages, causing IEEE and ACM to list different page numbers for some papers. Also, figures in these color-plate pages may or may not be the same as the figures on the main paper pages. When they were the same, we used the color version. Otherwise we collected both.

We corrected errors such as missing pages in the printed or digital library version (e.g., Dovey [@Dovey:1995:VPI]) and added additional pages found in conference proceedings.

We also found entries on IEEE Xplore that linked to a paper under a different title or in which the last page was the first page of the next paper. Some papers contained white pages or duplication which we excluded from the total paper pages count.

## Figure and Table Collection Procedure {#sec-algorithm}

We designed and implemented a new CNN-based data-driven solution to harvest figures and tables embedded in IEEE VIS research papers to avoid manual labeling.

The input to our CNNs is the paper pages and the output is a structured representation of all the figures and tables within the input files and the associated bounding box locations.

### Overview

The main idea behind our approach is to train a CNN with automatically synthesized papers.

Our approach works by `pasting' different paper component parts including figures, tables, and text onto a white image to create a "pseudo-paper" collection. These pseudo-papers are sufficient to guide CNNs to detect and localize the figures and tables from real documents. While the simulation approach has been used in other realistic environments [@tsirikoglou2020survey], ours is to our knowledge the first use for scholarly document analysis.

Our approach leverages the simple assumption that the <i>form</i> and <i>structural</i> content of a page are more important for detecting images than the factual content.

The advantage is that, in theory, it allows a CNN algorithm to act on any document layout and labels, even new and unknown ones. Rule-based or XML-based methods would require us to keep stipulating new rules or define suitable XML tags to cope with complex documents. Our method, in contrast, always generates its own synthetic appearance to minimize the differences between the training data and the real papers, to improve prediction accuracy as it produces accurate "ground-truth" data ([#fig-dummyPaperExample]).

### Training Data Preparation: Pseudo-Papers

The essential part of our approach is to treat training data as a composition of individual document elements, where the goals are (1) to record bounding boxes for each of the labels/component parts in a PDF image to produce high-quality labels for the training data; and (2) to synthesize appearance to minimize the differences between the training data and the real paper to some extent.

Our method is based on the observation that scholarly visualization documents are typically highly structured and formatted following certain format guidelines. To find the document entities and their composition, we began with collecting VIS paper PDFs. We browsed the dataset to understand what entities were present and what properties might influence CNN figure-extraction accuracy. We had the following observations.

- <b>Observation #1.</b> Since these are structured scientific publications, we assume a consistent structural appearance: (i) a first page with title and abstract, (ii) an inner page with or without figures, (iii) figures spanning a single column or two columns, and (iv) a last page that contains an arbitrary number of lines.
- <b>Observation #2.</b> Although the specific paper format has changed over the years, the papers generally have a consistently structured layout: (1) main text, (2) headers (journal name and authors), (3) single- or double-column abstracts, (4) figures, (5) tables, (6) figure and table captions, (7) bullet lists, and (8) equations.
- <b>Observation #3. </b> Figures and tables can occupy a single or double column size to fit one column or page width at a scale defined by authors. These scales are often between [0.5, 1]. There are also inline figures and figures that do not have captions. The white space between figures can range from large or small to none. We also noticed certain image characteristics. In particular, often papers from the earlier years are in black-and-white, including some unidentifiable images due to low scan quality.
- <b>Observation #4.</b> Abstracts in the earlier years are in single column format, changing to double-column format when papers became published in the <i>IEEE Transactions on Visualization and Computer Graphics</i>.

#### Textual Content

Following the first two observations above, we assembled the textual content (<i>body text</i> depicted in particular coordinates with particular fonts and styles, <i>document headers</i>, <i>paper titles</i>, <i>paper abstracts</i>, <i>captions</i>, <i>bullets and equations</i>) using Stribling et al.'s [@stribling2005scigen] SCIgen algorithm.

We generated paragraphs and inserted them into our rendering to match the structure. The actual text did not matter as we were only interested in identifying the paper figures. We also inserted <i>bullets and equations</i> because our pilot studies revealed that without this class label, bullets and equations from the real-paper were often mis-classified as <i>points</i>, a figure type.

We specified the abstract to be 6–15 lines long, the title to be at most 20 words, and captions to be no more than 6 lines long; this setting covers the majority of the content format.

#### Figure and Table Corpus

To reduce the requisite number of images and promote design variability, we re-purposed images from the MASSVIS dataset (http://massvis.mit.edu/) collected by Borkin et al. [@borkin2013makes]. We chose this set due to its broad coverage of science and web visualization images. We removed those figures with abundant textual content that would rarely appear in visualization papers to improve the similarity of the remaining infographics images to the IEEE VIS figures. We removed an image if it contained what is called chart junks and only kept those closely resembling paper images we had observed. This left us 74 area and pie charts, 181 bar charts, 165 line charts, 134 maps, 31 matrices, 60 photos, 65 point chart, 116 tables, 67 trees and network visualizations, and 230 figures containing more than one chart type.

Since the MASSVIS dataset focused on infographics, we also randomly sampled 131 spatial data visualization techniques from Li and Chen's [@li2018toward] analysis of the memorability of SciVis paper images to diversify the training data to extract images from papers in the entire visualization conference. This process resulted in 1,254 figure and table samples in total.

Papers from earlier years were black and white and might have the salt-and-pepper type of image noisy. This variation in image appearance such as brightness or contrast can work against our CNN's image detection accuracy. To match these visual characteristics, we doubled the 1,254 figure/table samples to 2,508 images by changing these images to black and white images, with various gray-scale variations. In total we produced 2,508 input images with 10 figure class labels (area and pie, bar, line, maps, matrix, photos, points, sciVis, tree and networks, multiples), and a table class listed in the extraction workflow. 

#### Annotated Paper Page Synthesis

We used the text and our limited figure and table corpus to automatically synthesize a large set of papers. We first created a blank image with a default $1075\times1400$ pixel resolution. Depending on the page format (Observation #1), we inserted the header, and the title and abstract first. The Month entry and the <i>vol.</i> numbers in the headers were randomly created. We then chose a random number of images ($\leq{2}$) from the figure and table cohort, rescale the image with a random scaling factor to fit the image width to 50-200% column width (Observation #3), and finally insert this image at a random vertical pixel location. The image is always centered in one or two columns.

We next added captions underneath figures and tables. Finally, we inserted body text in the white space and randomly broke the sentences into paragraphs. We recorded the accurate bounding box locations and sizes in this process.

As a proof-of-concept of our learning algorithm, we left out cases such as iconic figures without captions and inline figures. We also only used the current VIS paper format to position the title, abstract, main text, bullets and equations, and captions, and did not create subsections. Even with this proof-of-concept technique for configuring synthesized paper training examples, we found that CNNs provided reasonable accuracy of the trained classier for both the earlier and recent years. Our classifier, however, failed to extract some of the very small figures.

In total, we generated 13,000 pages (10,000 for training and 3,000 for validation), each having dimensions of 1075 x 1400 pixels and labeled by up to 17 class tags (1. body text; 2. title; 3. abstract; 4. header; 5. caption; 6. Bullets and equations; 7. area and circular chart; 8. bar chart; 9. line chart; 10. map; 11. matrix view and parallel coordinates; 12. multi-types (visualization that contains multiple types of visualizations);

13. photos; 14. point cloud; 15. SciVis; 16. Tables; and 16. Tree and network.) All these tags have accurate bounding box locations.

@figure #fig-dummyPaperExample Automatically rendered pseudo-paper pages in our training data generation with ground-truth labels.
  figures/fig-dummyPaperExample.png | width=100% | caption=bottom

The essential part of our approach is to treat training data as a composition of individual document elements, where the goals are (1) to record bounding boxes for each of the labels and components in a PDF image to produce high-quality labels for the training data; and (2) to synthesize appearance to reduce the differences between the training data and the real papers to some extent.

<b>Image and Text Corpora.</b> To reduce the number of training images needed and to increase training data diversity,

we used image collections from Borkin et al.'s MASSVIS dataset [@borkin2013makes] and from the SciVis memorability data by Li and Chen [@li2018toward]. Early papers are often black and white and may contain salt-and-pepper image noise. This variation in image appearance (brightness, contrast) can reduce our CNN's image detection accuracy. To match such visual variations, we doubled the figure/table samples

by converting these images to black and white, with a range of gray-scale variations.

We assembled the text corpus using Stribling et al.'s SCIgen [@stribling2005scigen] so the textural content remains coherent, although not necessarily being relevant to IEEE VIS (panel (a)).

<b>Pseudo-paper Corpora.</b> We used this image and text corpus

to automatically synthesize a large set of papers to depict <i>paper titles</i>, <i>abstracts</i>, (<i>body text</i>, <i>document headers</i>, <i>figures</i>, <i>tables</i>, and <i>captions</i>) ([#fig-dummyPaperExample]). Our document-production algorithm inserted the text, figures, and tables into white pages of particular size and coordinates with particular fonts and styles, to match the IEEE VIS paper structure. We also inserted <i>bullets and equations</i> because pilot tests revealed that, without them, bullets and equations from the real papers were often misclassified as <i>point-based visualizations</i> [@borkin2013makes], a figure type containing dot or scatter plots or similar elements.

In total, we generated 13,000 pages (10,000 for training, 3,000 for validation), each with

1075 x 1400 pixel resolution and labeled as selected categories of figure, table, or text ([#fig-dummyPaperExample]).

Each component on these pages features accurate bounding boxes.

### Integrating CNN Models for Figure Extraction

Next we trained two complementary CNN approaches, YOLOv3 [@redmon2018yolov3; @redmon2016you] and Faster R-CNN [@ren2015faster], independently for subsequent figure extraction from the actual papers. One may think about this combination as a means to boost performance of our learning algorithm since we only use a small set of labelled examples.

YOLOv3 is a single-stage detector network, and is fast and accurate for object detection.

The second Faster R-CNN [@ren2015faster] is a multi-stage proposal and sampling-based approach, where a certain number of candidates were sampled from a large pool of generated ROIs.

Both YOLOv3 and Faster-RCNN returned the four coordinates of each bounding box, along with a class label.

We implemented the training of both models under TensorFlow with a single GPU. For YOLOv3 we used the following properties: we used DarkNet-53 as the backbone, an initial learning rate of $10^{-4}$ that decays to $10^{-6}$, in 60 to 80 epochs with a batch size of 6. For Faster-RCNN, we used ResNet-101 (101 layers deep) as the backbone and turned on FPN (feature pyramid network) and Cascade R-CNN. We used the base learning rate of $10^{-2}$, which was adjusted automatically during the training. The model is typically trained in a similar number of epochs as used by YOLOv3, but with a batch size of 1 and requires a much longer time. Both models take an input image of arbitrary resolution and resize/pad it to a certain input size, before feeding it into the model. The input size ranges from 320–608 pixels for YOLOv3 and 640–800 pixels for Faster-RCNN. We monitored the mean average precision (mAP) and the bounding box precision on the validation set to make model adjustment and to compare the relative performance of the two models.

In the prediction stage, we used the paper PDFs that we downloaded by following the links in the VisPubData database [@isenberg2016vispubdata]. Excluding short papers, posters, panels, and keynote files, this resulted in a collection of 2,916 full papers for the years 1990–2019. We then first converted these PDFs to JPEG images using the UNIX command <i>convert</i> with a density of 200 DPI, yielding images that ranged from 1500 to 1600 pixels in width and 2050 to 2200 pixels in height. We then fed these JPEGs into the CNNs to obtain the labels of figures, tables, captions, etc.

After processing, we combined the two models' labeling results by merging the bounding boxes captured by Faster R-CNN (better localization) with any additional images detected and labeled by YOLOv3 (better detection) to create the initial set of predictions. We further tightened or expanded labeled bounding boxes to acquire accurate regions for each figure and table.

We trained two complementary CNNs, YOLOv3 [@redmon2016you] and Faster R-CNN [@ren2015faster], independently for subsequent figure extraction from the actual papers. One may think of this combination as a means to boost performance of our learning algorithm as we only used a very small set of labeled examples, compared to millions of training samples in other solutions [@siegel2018extracting].

YOLOv3 is a single-stage detector network—fast and accurate for object detection. Faster R-CNN [@ren2015faster] is a multi-stage proposal and sampling-based approach where a certain number of candidates were sampled from a large pool of generated ROIs. Both YOLOv3 and Faster R-CNN returned the four coordinates of each bounding box, along with class labels. We trained both models under TensorFlow and executed it on a single nvidia GeForce RTX 2080 Ti GPU, with 11 GB memory.

In the prediction stage, we downloaded the paper PDFs

by following the links in the VisPubData database [@isenberg2016vispubdata]. We excluded short papers, posters, panels, and keynote files, so our collection comprised 2,916 full papers for the years 1990–2019. We first converted these PDFs to PNG pixel images using the <i>convert</i> command with $\text{dpi} = 300$ and pixel resolution up to $2353\times3213$. This conversion was necessary to capture all images in their camera-ready rendered visual form in the paper PDF, including scanned pages from early years, vector images, pixel graphics, simple text versions,

and any combinations thereof. We then fed these images into the CNNs to extract

figures, tables, captions, etc. For each paper page, we thus produced the bounding boxes of the 17 classes (6 textual content, 11 figures/tables).

After model prediction, we used heuristics in [@ling2020deeppapercomposer] to combine both models' results by merging the bounding boxes from Faster R-CNN (better localization) with any additional images/bounding boxes detected by YOLOv3 (better detection) into an initial set of labeled bounding boxes. We further tightened or expanded these bounding boxes to acquire accurate regions for each figure and table. Since the visualization type is not of current interest and since CNN models make mistakes, we combined the 10 figure classes into a single <i>figure</i> label type in our post-processing.

### Fine-Grained Recognition and Data Validation

@figure #fig-cnnDecisionErrors Fine-grained human recognition to correct CNN errors. The orange boxes show the machine prediction and the green boxes the human results to curate bounding box regions.
  figures/fig-cnnDecisionErrors.png | width=100% | caption=bottom

Fine-grained recognition refers to the task of distinguishing very similar categories or correcting the results to obtain the ground truth. CNN results can lead to errors or imprecision in image detection and localization [@paliwal2019tablenet].

We obtained the final cohort by manually cleaning the CNNs' predictions using a collaborative annotation tool with two interfaces: one enables us to edit the content of the dataset

and the other provides an overview of the data collection by year (see supplementary materials Sec. B for these two interfaces).

We used the first interface to examine all pages in our dataset and check the labeling to remove, add, move, and resize the machine-generated bounding boxes as needed. After this individual pass, the first two authors of this paper used the second interface to verify the results for the entire dataset.

Through this process we cleaned 26,776 figures and 2,913 tables from all 30 years of the IEEE Visualization conference, as described in [#sec-dataset].

Using the manually cleaned data as the ground truth, we evaluated our CNN-based labeling following the evaluation metrics of PDFFigure2.0 [@clark2016pdffigures], using intersection over union ($IoU = area\; of\; overlap / area\; of\; union$) as 0.8. We found the overall <i>recall</i> of our CNN-based extraction approach on the VIS30K images to be 0.84, with <i>precision</i> 0.94 and F1 score 0.89. For this analysis we only used the "image" label in our dataset because our training phase images came from two limited datasets—they did not capture the full range of images in visualization papers. Nonetheless, we analyzed the entire dataset, including the early years with their low-quality images for which other algorithms would fail. We considered predicted figures and tables that did not exist in the final human-curated labels as false positives.

As a figure could contain multiples, we also considered it as detected if we detected such multiples in the form of several bounding boxes.

The present measurement results mean that our CNN model requires at least 22% manual effort (to add $16\%$ false negatives and remove $6\%$ false positives). Removing false positives requires us to detect duplicate "detection frames," while false negatives are images that go undetected. In addition to the cost of cleaning (22%), there are aspects of the manual labor that are difficult to measure, i.e., fine-tuning results that are considered correct using a machine's standard ($IoU \geq 80\%$), but not based on human-centered heuristics. [#fig-cnnDecisionErrors] shows three example cases when a user needs to locate and resize the bounding boxes (<i>region error</i>) or update the class labels manually (<i>class error</i>). These are instances of <i>region error</i> where subcaptions are excluded or included in the prediction of multi-composite views. <i>Class errors</i> are also corrected when a table is inferred to be a figure.

We estimate that about $20\%$ of the images required a final adjustment to fine-tune the CNNs' output.

## VISImageNavigator (VIN): Exploring Figures and Tables in The Literature {#sec-tools}

@figure #fig-VIN Our VISImageNavigator (VIN) interface and search engine. We arranged figures and tables using the brick-wall view a "brick wall" layout, the timeline view a timeline view, or the paper list view a paper list layout We color-coded the images with frames based on the conference types. Users can query the database, by <i>terms</i> (using authors' keywords or terms in titles and abstracts), by image type (figure, table, or both), by conference category (Vis, SciVis, InfoVis, VAST), or by year. A click on an image displays article details including authors and a hyperlink to the full PDF in IEEE's digital library.
  figures/fig-VIN.png | width=100% | caption=bottom

We posit that our ability to extract data must be accompanied by the community's ability to use, further classify, manage, and reason about the content of the figures and tables. Our second contribution is thus the design and implementation of VISImageNavigator (VIN; see [#fig-VIN] and visimagenavigator.github.io (http://visimagenavigator.github.io/)),

a lightweight online browser to view and query the dataset and its metadata.

VIN can be used to explore VIS figures and tables,

VIS publication venues, keywords, and authors over time.

### Browsing the Image Collection

The VIN interface has three styles: The <i>default browser layout</i> (the brick-wall view) was inspired by the VizioMetrix search engine [@lee2017viziometrics]. Figures are arranged next to each other following the "brick wall" metaphor. The second <i>timeline-centric paper piles</i> facilitates viewing temporal trends (the timeline view), while the last one presents a <i>paper-centric view</i> (the paper list view). Figure and table captions are available on demand. The images are ordered by conference year and by the order of appearance in the proceedings. VIN is not designed to support dedicated statistical analyses of the data itself.

We implemented

backend by indexing the authors, captions, and author keywords, crossed-linked to the paper keywords in keyvis.org (http://keyvis.org/) [@isenberg2016visualization]. We also implemented term-based search in titles and abstracts. The <i>by-title-and-abstract mode</i> enables users to directly search by title and abstract explore and often returns more complete results than searching images <i>by author keywords</i>, likely because not all papers comprise author keywords or these do not cover all aspects.

Naturally, the results can be sorted several ways: by author to study people's presentation styles or by year to retrieve the most recent images for a given search term.

Using VIN, the user can answer questions such as <i>‘Which figures are used in evaluation papers?’</i>

by searching for "evaluation" and reading the results. One can also just examine the figures but not tables or ask <i>‘What are the result figures</i>

in John T. Stasko’s evaluation papers?’ by filtering both the <i>authors</i> and <i>terms</i> fields (the timeline view).

Since VIS is the premier conference of our field, decisions about what topics appear and what methods are published can profoundly influence applications. Consider questions like <i>what illustrative visualization techniques have been developed?</i> and <i>what are the techniques in domains such as "brain imaging" and "quantum physics"</i>? (cf. see Fig. 10 of the supplemental material Sect. D). To answer this question using VIN, the user can query the term `brain'

to reveal diverse advances in showing tomography in the nineties, tensor lines, as well as metaphorical maps. In contrast, searching "quantum" returns fewer results with a major focus on depicting symmetrical structures. Switching to the paper-centric view reveals the paper titles that confirm that most `quantum' papers use volume rendering to show particle interactions.

### Use-Cases for VIS30K

We envision the following use-cases for VIN and VIS30K:

<b>1. Identifying Related Work.</b> Typically, when researchers search for related work, they either rely on text search in digital libraries or they manually follow trails of citations from one paper to the next. In addition to offering a text-based search in paper metadata, VIN offers a focused, visual way to quickly browse related work that is impossible with other research databases or generic online image search tools. This visual search can complement the traditional related work search and enable researchers to stumble upon papers with similar layouts, data representations, or interfaces that may not show up in text searches. Image overviews also help them to see and describe differences in data visualization styles spanning multiple years that may be more difficult to grasp from images confined to individual papers.

<b>2. Teaching and Communication.</b> Our image database and VIN can also be used to quickly find images for teaching and communication. By filtering out later years of the conference, for example, historic examples from the community can be retrieved and compared to the current state-of-the-art. Browsing the most recent years reveals new contributions and the latest advances. Our images are stored in a lossless format at a resolution that supports their use for teaching and communication. In addition, extracting paper references is made simple through the VIN interface (the paper list view). Further, there may be users outside the community who are interested in the types of representations published by the community but lack easy access to papers or are not accustomed to reading scientific content. For these groups of users, VIN can serve as an entry point to research in the visualization community and spark interest in exploring its work further. Thus, VIN also serves as a bridge to other communities.

<b>3. Understanding VIS.</b> Both the Visualization community itself and external researchers interested in the history of visual data analysis may be curious about the evolution of the field. Past efforts on understanding practices in the community were listed in [#sec-relatedwork]. Complementing this past work, our data and tool now offers overviews of our community's visual output both in the form of both figures and tables. Researchers can either engage assess and analyze the data qualitatively using VIN or download it to build additional tools that use their own metrics to support quantitative study of the image content.

<b>4. Tool Building and Testing.</b> Our database can be used by others to extend VIN or build novel tools for other types of image analysis tasks. For example, future projects could build a dedicated image similarity search tool on top of VIN, use the database as training data for machine learning algorithms, or look into visualizing image content (e.g. visual question answering and visualization re-targeting). The database can also be used for computer vision projects. Our results demonstrate that the state-of-the-art CNN solutions and figure and table extractions do not achieve human-level accuracy. This finding suggests that our VIS30K dataset could present a grand challenge for future benchmarking of machine learning research.

## Discussion and Conclusion {#sec-conclusion}

We introduce VIS30K, a curated and complete dataset of all figures and tables used in IEEE VIS conference publications over its

30-year history. We also provide a data exploration tool, VIN, that facilitates interactive exploration of this scholarly resource as well as a collection of the relevant metadata. For the first time, our VIN tool enables researchers and practitioners to search for approaches related to their own or solutions for their data analysis problems in a visual way—after all, most of us remember images we have seen in the past much better than the specific names of the relevant papers. Our search also enables researchers to quickly find related work they may not even be aware of, without requiring them to read and download several possibly related papers from digital libraries. In addition to these immediate benefits of our interactive search, our dataset will allow us to explore a number of interesting research questions in the future. For example, <i>how has visual encoding been used in the past, and has this changed over time? Do the three conference tracks use specific forms of encoding in a similar way or are there differences? How can we create a visualization with a similar style?</i>

Our work also has implications that arise from our specific extraction approach. We used CNNs to extract the image and table locations via generated pseudo papers, followed by a manual cleaning step to ensure quality. Without CNNs, a huge amount of manual work would have been needed. Without our manual cleaning, similarly, we could not have ensured our high data quality. While we worked on published papers, our hybrid CNN-manual approach is not limited to such documents: it could well be applied more broadly, e.g., to XML-based solutions such as GROBID [@lopez2009grobid]. We also anticipate that DeepPaperComposer [@ling2020deeppapercomposer], a newer model for non-textual content extraction can provide a scalable solution for information extraction from future VIS publications.

Our constructive experience could inspire future work on pipelines that seek to extract images and tables from documents.

Naturally, our work is not without limitations. Our dataset does not represent all of visualization scholarship. We examined papers in only a single venue and did not collect scholarly figures presented at other venues, e.g., EuroVis, PacificVis, CHI, and other related conferences. We also did not collect visualization-related journal articles in the <i>IEEE Transactions on Visualization and Computer Graphics</i> and in <i>IEEE Computer Graphics and Applications</i>. As the visualization field in itself is cross-disciplinary, we also did not examine domain-specific journals that provide applications and real-world impact (see an excellent review of visualization uses in studying the human connectome by Margulies et al. [@margulies2013visualizing]).

<b>Reproducibility.</b> We have released three data collections and our CNN models. The main contribution in this work is the VIS30K image collection and ground-truth bounding box types and locations of all images

released through the IEEE dataport at DOI 10.21227/4hy6-vh52. Metadata for our VIS30K dataset is accessible via a public Google spreadsheet (go.osu.edu/vis30k (https://go.osu.edu/vis30k)). The 13K training and validation data of the synthetic pages and their ground-truth and the text and image corpora are accessible via go.osu.edu/vis30ktrainingdata (http://go.osu.edu/vis30ktrainingdata). The tensorflow models we used are accessible online through the VIN website. We have also released the pre-trained CNN models at go.osu.edu/vis30kpretrainedmodels (http://go.osu.edu/vis30kpretrainedmodels).

## Acknowledgments

We thank Roger Crawfis for his hard copies of early conference proceedings and David H. Laidlaw for conference proceedings CDs. This work was partly supported by NSF OAC-1945347, NIST MSE-10NANB12H181, NSF CNS-1531491, NSF IIS-1302755 and the FFG ICT of the Future program via the ViSciPub project (no. 867378).

## Databases {#app-databases}

Our dataset collection includes figures and tables in the 2,916 conference and journal

publications of the IEEE VIS conference from 1990 to 2019. We store the IEEE VIS paper images in PNG format in our VIS30K data. Metadata of the dataset is accessible via a public Google spreadsheet (go.osu.edu/vis30k (https://go.osu.edu/vis30k))

whose columns <b>A–D</b> are:

1. The <b>paper DOI</b> as a unique identifier to cross-link to other databases such as VisPubData [@isenberg2016vispubdata], KeyVis [@isenberg2016visualization], and the Practice of Evaluating Visualization [@isenberg2013systematic; @lam2011empirical].
2. A <b>thumbnail of each image</b>, which is a low-resolution version of each image extracted from the paper. This provides a gateway to data analyses, e.g., through Google CoLab.
3. The <b>image type</b>: either figure (F) or table (T).
4. An <b>image link</b> that points to its web storage address where a full-resolution version is accessible through IEEE DataPort. Please note that all image files are copyrighted, and for most the copyright is owned by IEEE. Some have creative commons licenses or are in the public domain. Yet other images are subject to different, specific copyrights as indicated in the figure caption in the paper.

## Interactive Label Cleaning Tools {#app-cleaning}

[#wide-fig-cleaningTools] shows screenshots of two tools we used during our interactive cleaning process.

## Image Distribution in the Training Data Corpus {#app-images}

The diversity of image data in the training data is critical for developing useful image data extraction algorithms. We employed two databases collected by Borkin et al. [@borkin2013makes] and Li and Chen [@li2018toward]. We removed images if they contained abundant text. We construct an image dataset with 12 categories shown in [#wide-table-imageDistirbution].

@table #wide-table-imageDistirbution The image class distribution of our training data corpus. Our pseudo-paper page composer randomly pastes 10 classes of <i>figures</i> and one <i>table</i>, and one <i> bullets and equations</i> classes onto white paper pages. These images are subset of figures and tables from the MASSVIS and scientific visualization images collected by Borkin et al. [@borkin2013makes] and Li and Chen [@li2018toward].
  Table | Area and circles | Bars | Bullets and equations | Line chart | Maps
  232 | 148 | 362 | 380 | 330 | 268
  Matrix and parallel coordinates | Multiple types | Photos | Point-based | Scientific data visualization | Tree and Networks
  62 | 460 | 120 | 120 | 262 | 134

@figure #wide-fig-cleaningTools Screenshots of the tools used to clean the results of CNN-based labels. Although large labeled databases in natural scenes are becoming standard, they are comparatively rare in scholarly document databases. This tool is used for easily correcting, adding, and annotating figures and tables using the orange bounding boxes and tags.
  figures/wide-fig-cleaningTools.png | width=100% | caption=bottom

## Additional Use-Cases {#app-cases}

@figure #wide-fig-IllustrativeVis VIN use-case scenario: Identify work related to "illustrative visualization." This scenario illustrates a use case when the user identifies the related work. VIN offers a focused, visual way to quickly browser related work progressively. It can complement the traditional text-based related work search.
  figures/wide-fig-IllustrativeVis.png | width=100% | caption=bottom

In the paper we present three interfaces in an interactive web-based tool, VIN, that allows the general public to perform their own analyses on the entire 30 years of IEEE visualization image datasets. We show in this part example questions the VIN tool can help answer.

<b>What are the illustrative visualization techniques in literature?</b> Looking at images allows scholars to "see" the techniques invented over the years and obtain a gist of the development of techniques over time. [#wide-fig-IllustrativeVis] shows an exploratory process for someone, here Jerry, who has taken a visualization class in graduate school to explore techniques related to "illustrative visualization". Jerry puts "illustrative visualization" in the query by <i>author keywords</i> and ses that the tool returned 243 figures and 13 table images ranging from see-through views to distorted rendering to depth-based techniques. Jerry first observes that most of the early techniques were about transfer functions and then newer techniques address interactive exploration and augmented depth perception ([#wide-fig-IllustrativeVis](a)–(b)). The most recent work in 2019 is different enough to catch Jerry's attention in that only one paper at InfoVis was about non-spatial data ([#wide-fig-IllustrativeVis](a)). Wondering what that paper is about, Jerry switches to the paper-centric view to learn that it was about setting parameters in a high-dimensional space. Apparently this paper has a novel use of terminology compared to other papers, which largely focused on spatial data representation. Curious about why he did not see Ebert and Rheingans' work on shading-based illustrative visualization, Jerry tries a similar term `non-photorealistic rendering' and added `Penny Rheingans' to the author’s name field; now it returned several of Rheingans' and her students' work ([#wide-fig-IllustrativeVis](b)). Trying the same keywords and author’s field and filtering by `title and abstract' instead returns fewer results ([#wide-fig-IllustrativeVis](c)). Jerry learns that next time he should try both search options. Further exploration by updating the keywords to "illustration" reveals that this term was largely used in hand-drawn techniques ([#wide-fig-IllustrativeVis](d)).

@figure #wide-fig-carpendale VIN use-case scenario: Students searching for scholarly work by Prof. Sheelagh Carpendale at IEEE Vis and InfoVis. This scenario describes how VIN can facilitate learning and communication. It shows the types of representations published by a specific scholar in VIS.
  figures/wide-fig-carpendale.png | width=100% | caption=bottom

<b>What work has been published by Sheelagh Carpendale?</b> Assume that Andr\'e is a new PhD student working with Prof. Carpendale at Simon Fraser University who would like a quick understanding of Prof. Carpendale's work in interactive visualization before reading her other HCI (human-computer interaction) journal and conference papers. Andr\'e selects the author's name from the author category and then clicks the timeline view to obtain an overview of the work ([#wide-fig-carpendale]). He sees diverse contributions in visual representations and novel interaction techniques on tabletop and large displays. Since Andr\'e likes interactive techniques, Andr\'e quickly begins to explore the early papers related to focus$+$context. Curious what concepts these focus plus context describe, Andr\'e switches to the paper view. Here he learns that Dr. Carpendale published several focus$+$context applications in the area of biology.

Interested, Andr\'e decides that he should

read these papers to learn about the details.

@figure #wide-fig-app VIN use-case scenario: Paper images containing "brain" or "quantum" in the paper title or abstract. We see significant advances in brain visualization compared to those for exploring quantum data.
  figures/wide-fig-app.png | width=100% | caption=bottom

<b>What visualization applications center around quantum physics?</b> For Emma, a scholar whose goals are related to examine complex structures in quantum physics data, our VIN tool is a resource for research techniques she could adapt or reuse rather than reinventing the wheel. Emma knows that she could query "quantum" from the authors’ keywords or more specific terms in abstract and title that target specific design choices (e.g., showing the data with line or volume rendering) or stylistic decisions (e.g., color space and line styles) ([#wide-fig-app]).

She is interested in the most frequent visual encodings (e.g., what data attributes are mapped to which marks and channels) and best practices (e.g. the use of transfer functions in volume graphics).

She finds that the brick wall interface provides a better understanding of the design patterns, and shows which techniques are most frequently used to show topological structures. She understands that she could create new methods to meet the data exploration goals of the quantum physicists' new design goals.



