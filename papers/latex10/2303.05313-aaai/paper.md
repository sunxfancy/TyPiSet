@import figures
@import tables
@import listings
@article

# Refined Vision-Language Modeling for Fine-grained Multi-modal Pre-training
@author Lisai Zhang
@author Qingcai Chen
@author Zhijian Chen
@author Zhonghua Li
@author Yunpeng Han
@author Zhao Cao
@author textsuperscript rm 1 Second Author Name
@author textsuperscript rm 2 Third Author Name  textsuperscript rm 1
@abstract Fine-grained supervision based on object annotations has been widely used for vision and language pre-training (VLP). However, in real-world application scenarios, aligned multi-modal data is usually in the image-caption format, which only provides coarse-grained supervision. It is not only cost-expensive but also compute-expensive to collect object annotations and build object annotation pre-extractor for different scenarios. In this paper, we propose a fine-grained VLP scheme without object annotations from the linguistic perspective. First, we propose a homonym sentence rewriting (HSR) algorithm to provide token-level supervision. The algorithm replaces a verb/noun/adjective/quantifier word of the caption with its homonyms from WordNet. Correspondingly, we propose refined vision-language modeling (RVLM) framework to exploit the token-level supervision. Three refined tasks, i.e., refined image-text contrastive (RITC), refined image-text matching (RITM), and replace language modeling (RLM) are proposed to learn the fine-grained alignment. Extensive experiments on several downstream tasks demonstrate the superior performance of the proposed method.

## Introduction

Vision and language pre-training (VLP) greatly empower machines' ability to understand multi-modal data in recent years. VLP aims to understand multi-modal semantics like a human, who is able to recognize fine-grained alignment between image objects and tokens. However, in real-world application scenarios, aligned multi-modal data is usually in the coarse-grained image-caption format, it is an important challenge to learn fine-grained alignment from the coarse-grained supervision.

Most of the existing fine-grained VLP methods [@XITM; @MVPTR] learns cross-modal semantic alignment from an object-tag or object-phrase style supervision as Fig. [#fig.idea] (a). Since such fine-grained annotations are not available for the pre-training corpus, a common paradigm is extracting the object region features and their corresponding tags [@vlbert; @imagebert; @oscar; @vinvl] through off-the-shelf object detection models like Faster-RCNN [@fasterRCNN:2015].

Afterward, the object features are fed to the Transformer [@transformer] as a visual token, and self-supervision tasks such as masked language modeling (MLM) and image-text matching (ITM) are used to learn the multimodal representation.

Recent method [@MVPTR] extends the object-tag annotation to multi-grained objects-concepts using scene graph parser [@scene] and achieves significant performance improvement. A recent study has proved [@vinvl] that the effectiveness of these VLP methods highly benefits from the object detector quality. However, these off-the-shelf pre-extractors are built for certain scenes upon expensive bounding box annotations, which inevitably limits VLP's application to more general domains.

On the other hand, the object detector and scene graph parser need to infer on high-resolution images, which is proved [@ALBEF] to be compute-expensive.

@figure #fig.idea Illustration of the object annotation supervision, image caption supervision, and our proposed homonyms sentence rewriting (HSR) supervision schemes. Combined with the ground truth text, HSR provides token-level supervision without human labeling.
  figures/fig.idea.png | width=100% | caption=bottom

A weakly-supervised paradigm [@fashionbert; @vilt] to achieve fine-grained VLP without object annotations is regarding the image patches as visual tokens. However, removal of the object detector is reported [@vilt] to achieve lower performance. Recent work [@ALBEF; @li2022blip; @coca] use image-text contrastive (ITC) objective to the uni-modal encoder before fusing the multi-modal features. Together with MLM and ITM objectives on the multi-modal encoder, these models achieve excellent performance. However, it has been reported [@MVPTR] that these methods still fall short of the fine-grained approach when using the same order of magnitude training corpus.

Semantics of the vision modality, e.g.,textures, objects, and actions, are not naturally segmented from others, therefore it is hard to develop explicit fine-grained supervision from the vision modality. Fortunately, language symbols are naturally discrete, whose basic linguistic semantic units are tokens. It would be possible to create fine-grained self-supervision signals from language modality without human labeling. The MLM is a successful supervision from this perspective. However, most VLP methods are simply using the same MLM design as the BERT [@bert]. We argue that the language modeling supervision in VLP still lacks systematical exploration.

In this paper, we propose a refined vision-language modeling (RVLM) scheme for VLP. First, we propose a homonym sentence rewriting algorithm (HSR) to produce fine-grained supervision. As illustrated in Fig. [#fig.idea], we replace one verb/noun/adjective/quantifier token of a caption by it's homonyms from the WordNet [@wordnet]. The rewritten sentence is used as a negative sample, who's semantic differs from the original caption by only one token. Afterwards, we design three self-supervised objectives to capture the supervision. On the uni-modal encoders, a refined image-text contrastive (RITC) task maximizes the similarity between the image and the ground truth tokens, and minimize the similarity between the replaced tokens. On the multi-modal encoder, a replace language modeling (RLM) task predicts which token is the replaced one, and a refined image-text matching (RITM) task enforces the image-caption similarity to be higher than the image-rewritten text.

We demonstrate the effectiveness of the proposed fine-grained VLP framework on various downstream vision-language tasks. The RVLM outperforms weakly-supervised models significantly and is able to achieve compatible or better performance than the fine-grained supervised models.

Our main contributions can be summarized in threefold:

1. We present a fine-grained VLP scheme from linguistic perspective, which obtains token-level supervision by the HSR algorithm on image-caption pairs without object annotations.
2. A series of refined vision-language modeling tasks, i.e., RITC, RITM, and RLM, are designed to exploit the fine-grained supervision.
3. Extensive experiments conducted on several downstream vision-language tasks demonstrate the effectiveness of the proposed scheme. As a byproduct, we will release the codes, and involved parameters to benefit other researchers.

@figure #wide-fig.model Overall architecture of RVLM. The input caption T is rewritten for negative text T by the HSR algorithm. The uni-modal representation is learned through the refined image-text contrastive (RITC) objective. The multi-modal representation is learned through refined image-text matching (RITM) and replace language modeling (RLM) objectives.
  figures/wide-fig.model.png | width=100% | caption=bottom

## Related Work

### Fine-grained VLP

The object-level annotations used by the early VLP models are from the bottom-up and top-down features [@bottom], which are produced by a Faster-RCNN [@fasterRCNN:2015] pre-trained on Visual Genome [@VG]. [@lxmert; @vilbert] use two single-modal networks applied for text and images respectively, followed by a cross-modal transformer combining the two sources. Based on the object annotation, a mask object modeling objective is designed to learn the fine-grained corresponding between the objects and texts. The following methods [@visualbert; @unicoder; @uniter; @vlbert; @oscar] treat the ROIs as image tokens, and unified the image and text encoder by a BERT [@bert] network. These models improved the pre-training objectives to learn the cross-modal correspondence better and achieve better performance. VinVL [@vinvl] explores the importance of the object detector and achieves higher performance on downstream vision and language tasks using an improved object detector [@scene].

Recently, [@MVPTR] extend the object-tag supervision to multi-grained objects-concepts from scene graph parser [@scene]. Meanwhile, [@XITM] introduces the object box into the pre-training and proposes a phrase grounding objective. These multi-grained methods achieve significant performance improvement through richer object annotations. The object detector and scene graph parser are proved to be more compute-expensive [@ALBEF] than ViT [@VIT]. On the other hand, the models rely on expensive bounding box annotations for certain scenes, which inevitably limits VLP's application to more general domains. RITM explores fine-grained supervision independent of the object annotations from the language modality. Additionally, RITM is faster than these fine-grained VLP methods because it does not require the object features extraction stage.

### Weakly-supervised Fine-grained VLP

The weakly-supervised fine-grained VLP methods do not use object annotations. [@fashionbert] first explore patch-based image token for VLP in e-commerce retrieval. They split fashion images into patches and use the ResNeXt-101 [@resnext] to extract features as the visual input. ViLT [@vilt] propose to use the patches tokens as ViT [@VIT], which is totally convolution-free. Since there are no object annotations, the model is trained with ITM and MLM objectives. The model achieves a higher inference speed than the fine-grained models, but lower performance than the fine-grained VLP methods while using a similar corpus. ALBEF [@ALBEF] make up the performance gap by an align before fuse framework. The framework optimizes an ITC objective on the uni-modal encoder output and uses a momentum distillation network to guide the training process. Based on the framework, [@li2022blip; @coca] propose to use auto-regressive language generation as the language modeling task, and use the captioner to boost the training data scale. These methods achieve excellent performance with the augmented data. However, it has been reported [@MVPTR] that these methods still fall short of the fine-grained approach when using the same order of magnitude training corpus. These methods simply use the same language modeling objectives as the uni-modal pre-training BERT [@bert], and does not fully explore the language modeling tasks for vision and language. RITM proposes a refined language modeling scheme for VLP, which provides fine-grained supervision from language modality.

## Methodology

The proposed RVLM learns fine-grained cross-modal alignment from image-caption input I and T. As illustrated in Fig. [fig.model], the RVLM consists of three transformer modules: an image encoder and a text encoder for the uni-modal stage, and a cross-modal encoder for the multi-modal stage.

Formally, we first declare some notations. We use bold capital letters (e.g., X) to denote the matrices, and bold lowercase letters (e.g., x) for the vectors. The non-bold letters (e.g., x) are employed to represent the scalars and Greek letters (e.g., formula) to denote the parameters.

### Model Input

The input image I is spitted into 8x8 pixels' patches, and then encoded as sequence of embeddings: V=\ v_cls, v_1, ..., v_N \ following the ViT [@VIT], where v_cls is the embedding of the [CLS] token. The sentence T is tokenized as token index sequence T=\ w_cls, w_1, ..., w_L \ where L is the length of the WordPiece [@wordpiece] tokenizer output.

For the model pre-training, we rewrite the input text T as T through homonyms sentence rewriting for the fine-grained supervision. A masked text T is prepared for the MLM.

#### Homonyms Sentence Rewriting

The homonyms sentence rewriting (HSR) aims to provide a fine-grained negative sentence to the image. Based on the principle that token is the language's basic semantic unit, we can change one token of the sentence. The HSR supervision does not require object annotations.

In order to get a hard negative sentence, the semantic of the substitute should be related but different to the ground truth word. Therefore, we propose to choose the homonyms word of the selected token from the WordNet [@wordnet]. Since the captions are descriptive, we only select the concrete noun/adj/verb/quantifier words as the rewriting candidates.

As shown in the HSR module from the Fig. [fig.model], given a sentence T, we firstly extract the part-of-speech S of each word, then randomly select one substitute T_i from the noun/adj/verbs/quantifier where i is the word index. Then we search for the hypernyms from WordNet and go through their hyponyms to get the homonyms. If the word does hot have homonyms, we further search for the second-order hypernyms and their second-order hyponyms. The rewritten text T is then tokenized to T used for the uni-modal and multi-modal learning.

### Refined Uni-modal Learning

The uni-modal stage takes the V, T and T as input to learning their fine-grained uni-modal representations. We use a 6-layer transformer [@transformer] for both the text encoder and a 12-layer visual transformer ViT-B/16 [@VIT] as the image encoder. The inputs are encoded into the uni-modal representations V^u=\ v^u_cls, v^u_1, ..., v^u_N \, T^u=\ w^u_cls, w^u_1, ..., w^u_L \, and T^u=\ w^u_cls, w^u_1, ..., w^u_L \. Afterward, the representation is optimized through ITC and RITC.

#### Image-Text Contrastive Learning

ITC mainly considers coarse-grained alignment between the image and sentence. We use the infoNCE [@infonce] loss for the L2-normalized [CLS] representations h_v( v^u_cls) and h_w( w^u_cls), where h_v and h_w are linear projection layers for the text and image representation. Similar to [@ALBEF], a momentum network is used to assist the training. Denote the momentum's representations as h'_v( v'_cls^u) and h'_w( w'_cls^u), and the similarity between text and image as s(T,I')=h_v( w^u_cls)^ h_v( v'^u_cls), the text to image contrastive loss can be formulated as Eq. [equ-contrastive_t]:

where formula a learnable temperature parameter, N is the batch size and M is the momentum queue length. Symmetrically, we have Eq. [equ-contrastive_v].

The ITC loss is calculated using the cross entropy loss on the scores as:

#### Refined Image-Text Contrastive

The RITC loss is designed for the fine-grained similarity between the image and tokens. We compute the similarities between image and the tokens g =\h_v( v_cls^u)^ h_w( w^u_i)\_i=1^L and the rewritten text g =\h_v( v_cls^u)^ h_w( w^u_i)\_i=1^L. The linear projection layers share the same weights as the ITC. Afterward, we use the lower bound of g and g to measure the text-image similarity, so that the fine-grained alignment could be optimized using the margin loss as Eq. [equ.ritc]:

where formula is the margin hyper parameter. The RITC can be regraded as weakly supervised learning for the alignment between the image and tokens.

### Refined Multi-modal Learning

In the multi-modal stage, we enforce cross-modality semantics learning for coarse-grained alignment with RITM loss, and fine-grained alignment with MLM and RLM loss. The multi-modal encoder is a 6-layer cross-transformer that fuses the uni-modal representations into the language modality. It produces the multi-modal representation T^m, T^m and T^m for the caption, masked and rewritten texts.

#### Refined Image-Text Matching

The RITM loss learns a global representation of the text-image pair to predict if the text and image match. We employ two kinds of negative pairs for the matching. The first is the in-batch hard negative samples, which are selected according to the similarity scores from the uni-modal stage. The second is the image and rewritten text. The loss function is a two-fold binary classification loss on the [CLS] representation, which is calculated as Eq. [equ.ritm].

&+H( y^itm, p^ritm( T^m_cls)) equ.ritm

where y^itm and y^itm are 2-dimensional one-hot vectors representation the alignment label, H denotes the cross entropy function, p^ritm and p^ritm are one-layer linear projections with softmax that project the [CLS] representations into binary probability.

#### Mask Language Modeling

The MLM with visual clues is traditional and important for VLP. It utilizes multi-modal context to predict the masked words. In addition to the traditional setting that randomly masks out 15\% of the input tokens, we also mask the replaced token indicated by the HSR. Afterward, 80\% masked tokens are replaced by [MASK] and 10\% are replaced by random tokens. The MLM term is formulate as Eq. [equ.mlm]

where y^msk is a one-hot vocabulary distribution where the ground-truth token has a probability of 1, p^mlm is the model's prediction head network.

MLM objective learns fine-grained correspondence between the multi-modal context and the token through classification. There are two disadvantages: First, there may be many proper tokens to fill the mask, while the objective ignores the other correction tokens. Second, it does not directly learn the alignment between the multi-modal context and the token.

@table #tab.dataset Statistics of the pre-training datasets.
  Item | Value
  converted | table
@table #wide-tab.retrieval Image-text retrieval results on Flickr30K and COCO datasets in R@k metrics.
  Item | Value
  converted | table
#### Replace Language Modeling

The replace language modeling task predicts which token is replaced according to the multi-modal content. It makes up the two above-mentioned limitations of MLM. Firstly, the binary token alignment is certain. Secondly, the objective directly learns the fine-grained alignment between the image and tokens. The fine-grained alignment learning is weakly-supervised. The calculation of the loss is formulated as Eq. [equ.rlm]

where y^rlm is a one-hot distribution of length L, where the replaced token has a probability of 1, p^rlm is the model's prediction head network.

The full pre-training objective of RVLM is the combination of the above motioned terms:

The model is optimized end-to-end on the pre-training datasets to minimize L.

### Pre-training Datasets

We pre-train our model on a large-scale vision-language corpus, including MSCOCO [@coco], Visual Genome [@VG], Flickr30k [@flickr30k], Conceptual Captions [@cc][^fn1], SBU [@sbu] and OpenImages [@openimages]. Table. [#tab.dataset] shows the statistics of the image and text of the pre-training datasets.

We exclude the val/test splits of Flickr30K as [@MVPTR]. Additionally, we scale up RVLM as [@ALBEF] using a larger-scale web data Conceptual Concept 12M [@cc12M], which totally uses 14M images. The large SBU and Conceptual Captions datasets are reported [@hendricks] to be noisy, where the captions may not correspond exactly to the image. Therefore, the token-level supervision of HSR may be blurred by the noisy words. To solve the problem, we divide the training process into two stages: the first 30 epochs are trained on all pre-training corpus, and then 10 epochs on the two human-annotated MSCOCO and Visual Genome datasets.

### Implementation Details

The image encoder is initialized with the first 12 layers of MAE-base [@mae] weight, which is pre-trained on the ImageNet-1k without any labels. The text encoder and cross-modal encoder are initialized with the BERT-base [@bert] weights. The AdamW [@adamw] optimizer is adopted with a learning rate of 1e^-4 with 0.02 weight decay, and warm-up from the first 20 epochs, then linearly decay 10 epochs to 0. The batch size is set to 32 with momentum queue size 65536. The max sequence length of text tokens is set to 30. The model is trained with half-precision on NVIDIA DGX with Ubuntu system and 8 V100 GPU.

## Experiments

To evaluate the proposed method, we conducted extensive experiments on three kinds of downstream V+L tasks. We introduce each task and the experimental results below.

### Image-text Retrieval

We evaluate RITM for both image-to-text retrieval and text-to-image retrieval. The benchmarks are Flickr30K and COCO. The retrieval performance is measured by the recall at top-k samples (R@k). Three k values, R@1, R@5, and R@10, are reported for text-to-image retrieval and vice versa. The fine-tuning is optimized with L_u+ L_ritm using the same set of pre-training.

During inference, we employ the recall and re-ranking strategy as [@ALBEF] to improve retrieval efficiency. We first recall top-k candidates using the uni-modal similarity score as Eq. [equ.itc] for all image-text pairs, then calculate their ITM score for ranking. In addition, we also include the CXC [@CXC] metrics, which are reported to provide a more precise ranking for the COCO images.

Table [tab.retrieval] shows the image-text retrieval comparison between the RVLM and state-of-the-art VLP methods on COCO 5k and Flickr30k 1k test sets. Overall, the object annotation supervised methods perform better than the weakly-supervised methods. However, RVLM achieves comparable performance to object annotation supervised methods like MVPTR. Compared with the weakly-supervised methods, RVLM achieves higher performance, especially on the COCO dataset. On the 4M pre-training setting, RVLM outperforms ALBEF by 4.2\% and 4.1\% in terms of the R@1 score, indicating that RVLM learns better fine-grained alignments to distinguish similar images. Compared with the object annotation supervised MVPTR model, RVLM has a small 0.6\% gap in average to MVPTR on Flickr30k but outperforms it by 0.5\% on the COCO 5k test set.

Since some queries have multiple semantically aligned images or text [@CXC], we further conduct an experiment on the CXC metrics to verify our improvement on the COCO dataset. As the results in Table [#tab-cxc], RVLM still constantly outperforms the compared methods and achieves the highest improvement on the R@1 score, which qualifies that RVLM is good at learning fine-grained alignments.

[^fn1]: formula0.5M images are excluded for bad URLs.

@table #tab-cxc Image-text retrieval results on COCO dataset with CXC [@CXC] metrics.
  Item | Value
  converted | table
### Multi-Modal Classification

We evaluate RVLM on two widely-used multi-modal classification tasks, i.e., visual question answering (VQA) and visual entailment (VE).

VQA requires the model to select an answer given an image and a question as context. We use the commonly used VQA v2 [@vqav2] benchmark as the evaluation dataset. The evaluation metric is the accuracy on the answer selection. Following [@ALBEF; @cho2021unifying], we consider VQA as an answer generation problem. The RVLM takes the image and question as input and generates 3,192 candidate answers using a 6-layer transformer decoder.

VE is a fine-grained visual reasoning task to predict the relationship between an image and a text. The relationship categories are entailment, neutral, or contradictory. The evaluation metric is the accuracy of the relation classification. We follow the common practice of VLP [@ALBEF; @uniter] to formulate VE as a three-way classification problem, and predict the class probabilities using a multi-layer perceptron (MLP) layer on the [CLS] token representation T^m_cls of the multimodal encoder.

@table #tab-classification Multi-modal classification results on VQA v2 and SNLI-VE datasets (Models with ^ are weakly-supervised methods).
  Item | Value
  converted | table
Table [#tab-classification] shows the VQA and VE comparison between the RVLM and state-of-the-art VLP models. On both of the two tasks, object annotation based models are sightly better than existing weakly-supervised models. On the VQA v2 benchmark, RVLM outperforms other weakly-supervised methods and achieves close accuracy than the state-of-the-art object annotation supervised models, proving RVLM's effectiveness in learning fine-grained semantics. On the VE task, RVLM outperforms both of the two kinds of methods, proving the model's superior ability to learn cross-modal relationships.

### Weakly-supervised Visual Grounding

@table #tab-grounding Weakly-supervised visual grounding results on RefCOCO+ dataset.
  Item | Value
  converted | table
Visual grounding requires models to localize the region of the specific textual description from the input image. Our RVLM is fine-tuned on the RefCOCO+ [@refcocoplus] dataset. Since RVLM does not rely on any object box inputs, it can not use the bounding box annotations of the dataset as supervision. Therefore, we use the weakly-supervised setting following [@ALBEF] and fine-tune the 14M pre-trained model on the image-text matching score L_itc. During inference, we firstly obtain heatmaps on each pixel using Grad-CAM [@gradcam], and use them to rank the detected proposals provided by [@yu2018mattnet]. Table [#tab-grounding] shows the weakly-supervised visual grounding comparison results on RefCOCO+. RVLM outperforms existing weakly-supervised methods on both the two test sets, proving its ability in learning fine-grained alignments.

@figure #wide-fig-visualization Visualization of the Grad-CAM on cross-attention maps between region and words (Better viewed with zoom-in). The images surrounded by green or blue boxes are from the sentence with corresponding words.
  figures/wide-fig-visualization.png | width=100% | caption=bottom

### Further Analysis

#### Fine-grained Alignment Visualization by Grad-CAM

To inspect the token-level alignment learned by RVLM, we visualize the cross-attention map on the image for each word using Grad-CAM. A few visualizations are provided in Fig. [fig-visualization]. In the first row, both the nouns (e.g., alarm and post) and verbs (mount) are aligned to their corresponding regions. Specially, we show the attention map of the substitute word "roman" and "arabic" for the same content. RVLM aligns "roman" correctly, and the "arabic" was not aligned to the roman numbers. The second row includes the quantifier words "one" and "two", which are aligned to correct number of regions on the giraffes. The third row shows the fine-grained alignment between the image and multiple objects. It can be observed that the tokens are precisely aligned to the objects. Specifically, the two verbs, "drink" is correctly connected to the cup and mouth, and "hold" to both hands, proving that RVLM is able to distinguish the verbs. The two nuns, "cup" and "bag" are also correctly located, verifying RVLM's fine-grained alignment capability.

@table #tab-ablation Ablation study on the VE and image-text retrieval task. R@1 score is used on COCO 5k test set.
  Item | Value
  converted | table
#### Ablation study

We conduct detailed ablation studies on SNLI-VE and COCO 5k datasets to analyze the effectiveness of each proposed component. Specifically, we remove the RITM, RLM, and RITC loss in the second stage of pre-training. We also verify the HSR strategy by using randomly selected words for rewriting. The variants are trained using the same hyper-parameters and epoch. Table [#tab-ablation] shows the results of the two benchmarks. It could be observed that the removal of each component results in a performance decrease for both tasks. Using randomly selected words for rewriting results in a significant performance decrease, proving the effectiveness of homonyms words.

## Conclusion

In this paper, we proposed a novel refined vision-language modeling (RVLM) for weakly-supervised fine-grained vision-language pre-training. Instead of using object annotations, we proposed a homonyms sentence rewriting (HSR) algorithm to produce a token-level negative sentence. To capture the fine-grained supervision from the rewritten sentence, a refined image-text contrastive loss (RITC) is proposed to learn the fine-grained alignment at the uni-modal stage, and refined image-text matching (RITM) and replace language modeling (RLM) task at the multi-modal stage. Extensive experiments and analysis showed that RVLM outperformed state-of-the-art models on several downstream benchmarks.

Several future directions and improvements could be considered. Our main objective was to show the potential of the weakly-supervised refined vision-language modeling framework.

The HSR only provides token-level supervision, a phrase-level rewriting strategy could be considered to develop phrase-level supervision. Besides, developing the rewriting technique for image modality is also promising for fine-grained supervision.

