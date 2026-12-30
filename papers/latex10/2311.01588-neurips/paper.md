@import figures
@import tables
@import listings
@article

# Domain Adaptive Graph Neural Networks for Constraining Cosmological Parameters Across Multiple Data Sets
@author Andrea Roncoli
@author Aleksandra  'Ciprijanovi 'c
@author Maggie Voetberg
@author Francisco Villaescusa-Navarro
@author Brian Nord
@abstract Deep learning models have been shown to outperform methods that rely on summary statistics, like the power spectrum, in extracting information from complex cosmological data sets. However, due to differences in the subgrid physics implementation and numerical approximations across different simulation suites, models trained on data from one cosmological simulation show a drop in performance when tested on another. Similarly, models trained on any of the simulations would also likely experience a drop in performance when applied to observational data. Training on data from two different suites of the CAMELS hydrodynamic cosmological simulations, we examine the generalization capabilities of Domain Adaptive Graph Neural Networks (DA-GNNs). By utilizing GNNs, we capitalize on their capacity to capture structured scale-free cosmological information from galaxy distributions. Moreover, by including unsupervised domain adaptation via Maximum Mean Discrepancy (MMD), we enable our models to extract domain-invariant features. We demonstrate that DA-GNN achieves higher accuracy and robustness on cross-dataset tasks (up to 28% better relative error and up to almost an order of magnitude better  ^2). Using data visualizations, we show the effects of domain adaptation on proper latent space data alignment. This shows that DA-GNNs are a promising method for extracting domain-independent cosmological information, a vital step toward robust deep learning for real cosmic survey data.

## Introduction

Accurate determination of cosmological parameters using big data from astronomical surveys is a task of paramount importance in modern science. Historically, the extraction of valuable cosmological information has relied on computing summary statistics [31, 16, 15]. More recently, deep learning methods, such as 2D and 3D Convolutional Neural Networks (CNNs), showed great promise in extracting rich non-linear information that summary statistics struggle to capture [32, 39, 29]. However, CNNs lack scale-invariance, as their analysis is firmly anchored to the grid size of the convolutional kernels, while any information on scales below that is lost. Choosing a superfine grid to avoid information loss, though, would simply yield almost entirely zeros in case of sparse and irregular data, such as galaxy clusterings. Thus, CNNs result in an inadequate method for structured sparse data. In contrast, Graph Neural Networks (GNNs) [23, 4, 49, 46] can handle structured cosmic web data in a scale-free manner [41, 14]. As with any other model, the typical procedure is to train GNNs on labeled data (like simulations) and then infer cosmological parameters from unlabeled data (like observations). However, there is a significant risk of these models not generalizing in the presence of the domain shift between simulations and observations. Systematic biases have been demonstrated even in experiments that train and test on simulations with different subgrid physics [@ref41]. Domain adaptation (DA) techniques [11, 43, 18, 27] can be used to increase model robustness to this type of domain shift. Here we propose the use of Domain Adaptive Graph Neural Networks (DA-GNNs) and investigate the utility of distance-based DA losses i.e., Maximum Mean Discrepancy (MMD) [@ref6]. MMD is an unsupervised DA technique because it does not require labeled data, which is paramount for future applications on observations. We show that our domain-adaptive models achieve stronger generalization across datasets than regular GNN models. Our work is a significant step towards building future models trained on simulations, yet robust enough to work on observational data.

<b>Related Work </b> GNNs have shown great potential for extracting information from large sparse datasets, such as the distribution of galaxies, galaxy clusters, and cosmic large-scale structures [25, 28, 41, 33, 42, 14]. Unfortunately, due to the complexity of most deep learning models, they often learn dataset-specific features, which renders them useless when testing on a different dataset (different simulations or astronomical observations). In astronomy, it has been shown that DA techniques applied to different types of CNNs can substantially improve model performance in cross-dataset applications [8, 10, 9, 37, 21, 2]. Recently, it has been shown that DA can be used on other types of deep learning algorithms such as GNNs [12, 24, 45, 47, 7, 44, 17]. However, DA on GNNs has not been used for any astrophysics or cosmology applications.

## Data and Methods

<b>Data</b> We use galaxy catalogs from the CAMELS [@ref38]] magneto-hydrodynamic simulations, which follow the evolution of dark matter particles and fluid elements (baryons) from redshift z = 127 to z = 0. We use snapshots at z = 0 from two different simulation suites: 1) IllusrisTNG [@ref30] was generated with Arepo2  and employs the IllustrisTNG subgrid physics model; 2) SIMBA [@ref13] was generated with Gizmo3  and employs the SIMBA subgrid physics model. Using two independent models and codebases to simulate galaxies, cosmic gas, and large-scale structures is critical to assess the generalization potential of the machine learning models. In particular, we use the LH set of both suites, which contains 1000 simulations evolved with different random seeds and different values of two cosmological parameters (total matter density  _{m} and the amplitude of density fluctuations  _{8}) and four astrophysical parameters (A_{SN1}, A_{SN2}, A_{AGN1}, A_{AGN2} related to supernovae efficiency and active galactic nuclei (AGN) feedback, respectively). We use the following features from the galaxy catalogs as input to our models: 3D positions, stellar mass, stellar radius, stellar metallicity, and maximum circular velocity.

<b>Methods</b> Following [@ref41], we generate graphs from 3D galaxy catalogs; these graphs are rotation and translation invariant with respect to the catalogs themselves. We later feed them as inputs to the DA-GNN, using the same architecture as in [@ref41], to allow for fair comparison of the results, with the addition of DA techniques. The model is composed of two parts. The first part is a graph encoder that transforms the graphs into a vector in the latent space through graph blocks [@ref4]. The second part is a simple feedforward network that performs regression, predicting the posterior mean   and standard deviation   of the  _{m} cosmological parameter. This can be achieved by minimizing the following loss [26, 40]:





where  _{m,i} is the ground-truth value for the i-th sample in the training set batch, and  _i and  _i are the mean and standard deviation, respectively, predicted for sample i.

### Domain Adaptation

Our objective is to create models that generalize across domains i.e., cosmology simulations with different subgrid physics implementations. To assess this, we train on IllustrisTNG and test on SIMBA – and vice versa. We experiment with the use of MMD, a distance-based DA technique. MMD measures the distance of two probability distributions, based on the notion of embedding probabilities in a reproducing kernel Hilbert space. We include an MMD-based component in the network loss function, following [8, 48]. For two distributions Z^1 and Z^2 (with N samples each), this is calculated as:

where k is the Gaussian Radial Basis Function kernel and z^p_q is the sample q of distribution p (Z^1 or Z^2) [6, 34, 22, 48, 8]. The loss is calculated on the latent space distributions produced by the graph encoder when processing samples from SIMBA and IllustrisTNG sets. Our final objective function is  {L} =  {L}_{ , } +    {L}_{MMD}, where     0 controls the relative contribution of the MMD loss and is a hyperparameter of the model. We find that     0.1 for the best-performing models in this work. The MMD component of the total loss causes the graph encoder to generate similar latent distributions for both simulations, which will improve the performance of the regressor on cross-dataset tasks.

<b>Optimization and Computing Resources</b> We performed experiments on NVIDIA A100 40GB GPU. For each of the models, implemented using PyTorch Geometric [@ref19], we perform a hyperparameter search using the Optuna library [@ref1], with 50 trials per model. More details on code performance, model implementations, and selected hyperparameters can be found in the publicly available code.

### Evaluation

We split both IllustrisTNG and SIMBA data into training/validation/testing sets with a proportion of 70%/15%/15%. During training, we save the final models at the epoch with the best validation score. For performance metrics, we use the mean relative error   (reported in percentages), the coefficient of determination R^2, and the  ^2 (N = 150 test points), measured as:



where  { }_{m} is the mean of { }_{m} value in the test set. A value of  ^2 close to 1 suggests that the standard deviations are correctly predicted and can be seen as minimizing the second term of Equation 1. A higher (lower) value can be seen as an underestimation (overestimation) of the uncertainties [@ref3].

## Results

DA-GNN achieves significantly better results (up to 28 % better relative error   and up to almost an order of magnitude better  ^2) on cross-domain generalization with respect to CosmoGraphNet, whilst achieving comparable results on the same domain test set , as shown in Table 1 and Figure 1. In [@ref39], the authors were able to infer the value of  _{m} with higher cross-domain accuracy. However, that analysis utilizes the full matter surface density maps i.e., 2D images, instead of the full 3D galaxy distributions. In [@ref14], the authors propose a GNN-based model that performs well cross-domain when trained on the Astrid simulation [@ref5] alone. However, this apparent robustness is achieved by choosing Astrid as the training set and by using input features that are less subject to simulation code variability – galaxy positions and 1D velocities. When authors try training on other simulations or using more simulation-dependant parameters (e.g., stellar mass), cross-dataset performance drops significantly. Therefore, domain-shift robustness across different cosmological datasets requires DA.



@table #tab-results Comparison of results: No Domain Adaptation (top) and MMD (bottom).
  Item | Value
  converted | table
@figure #fig-SIMBA Comparison of models without (top row) and with DA (bottom row), trained on the SIMBA suite. Training data graphs include 3D positions, maximum circular velocity V_max, stellar mass M_ , stellar radius R_ , and stellar metallicity Z_ . From left to right, we report: a scatter plot for the value of  _m on 1) the same domain, 2) cross-domain and 3) the isomap showing how the GNN is encoding the two datasets in the latent space (SIMBA - triangles, IllustrisTNG - circles). In the non-domain adapted isomap, ellipses highlight regions where distributions lie, showing the difference between simulation encodings that leads to a substantial drop in performance on the cross-domain task.
  figures/fig-SIMBA.png | width=100% | caption=bottom
textIn Appendix [app-plots], the IllustrisTNG counterpart of this plot is presented.

<b>Latent space organization </b> Isomaps are two-dimensional projections of the multi-dimensional latent space [@ref35]. Figure 1 shows the difference in the latent space structure without (top row) and with (bottom row) DA. Ellipses in the top right isomap highlight how the two distributions are encoded in different regions of the latent space. Without the MMD loss, the model encodes samples with very different values of  _m close to each other, if they originate from different simulations (circles and triangles of different colors are overlapping). This scenario leads to the fragility of the regressor, which cannot learn to output different values for the same latent space encodings. On the contrary, the DA-GNN (bottom right plot) correctly encodes the samples in a domain-invariant way. Visually, circle and triangle distributions are overlapping, which indicates domain mixing. Furthermore, the direction in the color gradient shows that the DA-GNN encodes information such that the regressor can now more correctly predict cosmological parameters based on the encodings of both simulations.

## Conclusions

We propose and demonstrate a method for unsupervised DA for cosmological inference with GNNs. We use an MMD-based loss to enable the domain-invariant encoding of features by the GNN. This approach enhances cross-domain robustness: compared to previous methods, DA-GNNs reduce prediction error and improve uncertainty estimates.

<b>Limitations</b> The cross-domain accuracy remains worse when compared to single-domain performance. Although reaching the same accuracy might not be possible, more flexible approaches such as adversarial-based DA techniques [20, 36], instead of distance-based ones such as MMD, might yield better results. Moreover, due to computational and time constraints, our models have been trained and tested only on two of the four available CAMELS simulation suites. Using more suites would yield better cross-domain efficacy and reliability at assessment time. These limitations will be addressed in future work.

This manuscript has been supported by Fermi Research Alliance, LLC under Contract No. DE-AC02-07CH11359 with the U.S. Department of Energy (DOE), Office of Science, Office of High Energy Physics.

This work was supported by the EU Horizon 2020 Research and Innovation Programme under the Marie Sklodowska-Curie Grant Agreement No. 690835, 734303, 822185, 858199, 101003460.

The CAMELS project is supported by the Simons Foundation and the NSF grant AST2108078.

The authors of this paper have committed themselves to performing this work in an equitable, inclusive, and just environment, and we hold ourselves accountable, believing that the best science is contingent on a good research environment. We acknowledge the Deep Skies Lab as a community of multi-domain experts and collaborators who have facilitated an environment of open discussion, idea generation, and collaboration. This community was important for the development of this project.

Furthermore, we also thank the anonymous referees who helped improve this manuscript.

<b>Author Contributions:</b>

A. Roncoli: <i>Methodology, Software, Validation, Formal analysis, Investigation, Writing - Original Draft, Visualization</i>;

A.  'Ciprijanovi 'c: <i>Conceptualization, Methodology, Project administration, Resources, Software, Supervision, Writing - Original Draft, Funding Acquisition</i>;

M. Voetberg: <i>Software, Writing (review and editing)</i>;

F. Villaescusa-Navarro: <i>Software, Writing (review and editing)</i>;

B. Nord: <i>Supervision, Resources, Writing (review and editing)</i>.

## Appendix

## Additional Plots



@figure #fig-Illustris Comparison of models without (top row) and with DA (bottom row), trained on the IllustrisTNG suite. Training data graphs include 3D positions, maximum circular velocity V_max, stellar mass M_ , stellar radius R_ , and stellar metallicity Z_ . From left to right, we report: a scatter plot for the value of  _m on 1) the same domain, 2) cross-domain and 3) the isomap showing how the GNN is encoding the two datasets in the latent space (IllustrisTNG - triangles, SIMBA - circles). In the non-domain adapted isomap, ellipses highlight regions where distributions lie, showing the difference between simulation encodings that leads to a substantial drop in performance on the cross-domain task.
  figures/fig-Illustris.png | width=100% | caption=bottom
