@import figures
@import tables
@import listings
@article

# Convolutional Filtering on Sampled Manifolds
@author Zhiyang Wang \qquad Luana Ruiz^ \qquad Alejandro Ribeiro
@abstract The increasing availability of geometric data has motivated the need for information processing over non-Euclidean domains modeled as manifolds. The building block for information processing architectures with desirable theoretical properties such as invariance and stability is convolutional filtering. Manifold convolutional filters are defined from the manifold diffusion sequence, constructed by successive applications of the Laplace-Beltrami operator to manifold signals. However, the continuous manifold model can only be accessed by sampling discrete points and building an approximate graph model from the sampled manifold. Effective linear information processing on the manifold requires quantifying the error incurred when approximating manifold convolutions with graph convolutions. In this paper, we derive a non-asymptotic error bound for this approximation, showing that convolutional filtering on the sampled manifold converges to continuous manifold filtering. Our findings are further demonstrated empirically on a problem of navigation control.

## Introduction

Applications involving structured data in non-Euclidean domains are attracting more and more attention these days, including but not limited to robot coordination [@li2020graph; @wang2020learning], resource allocation over wireless networks [@wang2022stable] and 3D shape analysis [@zeng20193d; @devanne20143]. Graph convolutional filtering [@ortega2018graph; @gama2019convolutional] and manifold convolutional filtering [@wang2022convolutional; @masci2015geodesic] have become the top choices to process information over these non-Euclidean domains. This can be attributed to the fact that the convolution operation consists of local diffusions over the geometric structure, which capture features that are shared across the whole domain. Moreover, convolutional filtering provides the fundamental block for constructing deep learning architectures, which are powerful models [@bronstein2017geometric] to solve a wide range of geometric problems.

Unlike graphs, which are discrete objects, manifolds are not directly accessible in general because they are infinite-dimensional continuous spaces [@zeng20193d; @wang2022convolutional]. Instead, we typically have access to a set of points sampled from the manifold, or a <i>sampled manifold</i>. In many manifold problems, a <i>graph</i> capturing both the local and global connection structure is built from this sampled manifold to approximate the underlying continuous manifold [@shi2020point; @wang2022stable]

(herein, we use the terms <i>sampled manifold</i> and <i>graph</i> interchangeably). Convolutional filters constructed on graphs have been used to approximately process information over the manifold, which has been supported both experimentally and theoretically [@bronstein2017geometric; @monti2017geometric; @wang2022convolutional]. However, an explicit non-asymptotic theoretical result closing the gap between graph convolutional filtering and manifold convolutional filtering is still lacking.

<b>Contributions.</b> In this paper, we define manifold filtering as a convolutional operation based on diffusions that are defined as exponentials of the Laplace-Beltrami (LB) operator L of the embedded manifold M ^ N [@wang2022convolutional]. Graphs are constructed by sampling a set of points uniformly over the manifold, with edge weights given by application of a Gaussian kernel. Denoting the graph Laplacian L_n^, we derive upper bounds for both the operator norm difference and the difference between the spectra of the graph Laplacian L_n^ and the LB operator L. Then, to deal with the infinite dimensional spectrum and the sharp variations in the high frequency domain of LB operator L, we import the definition of the Frequency Difference Threshold (FDT) filters (Definition [#def-alpha-filter]) [@wang2021stability] to separate the spectrum into finite eigenvalue partitions. Finally, we show that when applying FDT filters to graphs sampled from the manifold, graph filtering converges to the manifold filtering with a non-asymptotic approximation bound in the order of n^-1/(2d+8) (Theorem [#thm-converge-MNN]).

<b>Related Works.</b> Graph convolutional filtering has been thoroughly discussed in previous works [@ortega2018graph; @shuman2013emerging; @gama2019convolutional]. A large number of works have studied the convergence of graph filters, such as [@ruiz2020graphon] and [@keriven2020convergence] which consider graphs that are dense or relatively sparse, and which are both sampled from a graphon model. Unlike the graphon, the manifold is more realistic and can be seen as a limit for graphs that have finite degree [@calder2019improved]. Convolutional filtering in manifolds has been discussed in [@wang2022convolutional; @masci2015geodesic; @monti2017geometric], with different definitions depending on how the graphs are sampled from manifolds. The connection between graph filtering and manifold filtering has been discussed in [@wang2022convolutional]. In this paper, it is proved that manifold filtering can recover graph filtering by discretization in both the space and time domains; and that filtering on graphs sampled from the manifold converges to manifold filtering. However, there are no theoretical convergence rates. In the present paper, we extend upon the results of [@wang2022convolutional] by proving a non-asymptotic approximation bound for graph filters sampled from manifold filters.

## Preliminary definitions

In order to relate graph filters and manifold filters, we start by reviewing the basic setup as well as the graph signal processing and manifold signal processing frameworks.

### Graph signal processing: graph filters

We consider an undirected graph G = ( V, E, W) with V, | V | = n, representing the set of nodes and E V V the set of edges. The weight function W: E assigns weights to the edges. Graph signals x ^n are defined as data supported on the graph, with the i-th element x_i representing the datum at node i [@ortega2018graph; @shuman2013emerging].

The so-called graph shift operator (GSO) S ^n n is typically selected to be the Laplacian matrix, the normalized Laplacian or the adjacency matrix, which encodes the graph sparsity pattern. The application of the GSO to a graph signal leads to a diffusion of the data over the edges. Specifically, for each node i, the GSO diffuses the signals on the neighboring nodes x_j scaled with the proximity measure [ S]_ij to this node i. I.e. [ S x]_i= _j,(i,j) E[ S]_ijx_j. Based on this notion of diffusion, we can then define graph convolutional filters as a shift-and-sum operation

h_ G( S) x = _k=0^K-1 h_k S^k x, eqn-graph_convolution

where \h_k\_k=0^K-1 are the filter coefficients [@gama2019convolutional; @ortega2018graph].

For an undirected graph G, the GSO is symmetric and thus can be diagonalized as S= V V^H, with formula containing the graph eigenvalues and V the graph eigenvectors. By replacing the GSO by its eigendecomposition, we can thus write the spectral representation of the graph convolution as

V^H h_ G( S) x = _k=1^K-1 h_k ^k V^H x = h( ) V^H x. eqn-graph_convolution_spectral

The frequency response of graph convolution can therefore be written as h( )= _k=0^K-1 h_k ^k, which only depends on the coefficients h_k and the eigenvalues of S.

### Manifold signal processing: manifold filters

We consider a compact smooth differentiable d-dimensional submanifold M embedded in some Euclidean space ^ N, and a measure formula over the manifold M. Manifold signals are defined as scalar functions f: M supported on M. The inner product of functions f, g L^2( M) can be defined as

with d (x) representing the volume element with respect to measure formula. Therefore, the energy of manifold signal f is naturally given as \|f\|^2_L^2( M)= f,f _L^2( M). We consider manifold signals with finite energy, i.e., f L^2( M).

The manifold is locally Euclidean and the local homeomorphic Euclidean space around each point x M is defined as the tangent space T_x M. The disjoint union of all tangent spaces over M is denoted T M. The <i>intrinsic gradient</i> : L^2( M) L^2(T M) is the differentiation operator and maps scalar functions to tangent vector functions over M [@bronstein2017geometric]. The adjoint of formula is the <i>intrinsic divergence</i>, which is defined as div: L^2(T M) L^2( M). The Laplace-Beltrami (LB) operator L: L^2( M) L^2( M) can be defined as the intrinsic divergence of the intrinsic gradient [@rosenberg1997laplacian]. More formally,

L f=- div f. eqn-Laplacian

The LB operator measures the difference between the function value at a point and the average function value over the point's neighborhood [@bronstein2017geometric], similar to graph Laplacian matrix.

The manifold convolution of h: ^+ and the manifold signal f L^2( M) is called a manifold filter with impulse response h, and is defined by leveraging the heat diffusion dynamics [@wang2022convolutional]. Explicitly, this filter, denoted h, is given by

g(x) = ( h f)(x) := _0^ h(t)e^-t Lf(x) dt = h( L)f(x) .

This is a spatial manifold convolution operator because it is parametrized by the operator L and directly operates on points x M.

The LB operator L is self-adjoint and positive-semidefinite. These facts, together with the compactness of M, imply that L has a real, positive and discrete eigenvalue spectrum \ _i\_i=1^ such that L _i = _i _i, where _i is the eigenfunction associated with eigenvalue _i. The eigenvalues are ordered in increasing order as 0< _1 _2 _3. The eigenfunctions are orthonormal and thus form an eigenbasis of L^2( M) in the intrinsic sense.

Denoting [ f]_i= f, _i _L^2( M)= _ M f(x) _i(x) d (x) and e^-t L _i = e^-t _i _i, the manifold convolution can be represented in the manifold frequency domain as

[ g]_i = _0^ h(t) e^-t _i d t [ f]_i .

Hence, the frequency response of the filter h( L) is given by h( )= _0^ h(t) e^- t dt, which depends only on the function h and on the eigenvalues of the LB operator.

Summing over all i, we thus get

g = h( L)f= _i=1^ h( _i)[ f]_i _i. eqn-spectral-filter

## Convergence of filtering on sampled manifolds

Our goal is to derive a non-asymptotic approximation bound for manifold filtering on sampled manifolds, providing theoretical guarantees when the sampled manifold is modeled as a graph and showing that graph filtering can be used to approximate manifold filtering. We start by constructing the graph corresponding to the sampled manifold.

### Sampled manifolds as graphs

Let X=\x_1, x_2, x_n\ be a set of n points sampled uniformly and independently at random from the d-dimensional manifold M according to measure formula. The empirical measure associated with d is p_n= 1n _i=1^n _x_i, where _x_i is the Dirac measure supported on x_i. Similar to the definition of inner product in L^2( M) \eqrefeqn:innerproduct, the inner product in L^2( G_n) is defined as

The norm in L^2( G_n) with measure p_n is therefore \|u\|^2_L^2( G_n) = u, u _L^2( G_n) for u,v L^2( M). For signals u, v L^2( G_n), the inner product is u, v _L^2( G_n) = 1n _i=1^n [ u]_i[ v]_i.

From X, we construct an undirected graph G_n by seeing the sampled points as nodes. The weights of the edges connecting nodes x_i and x_j are determined by

w_ij= 1n 1 (4 )^d/2 (- \|x_i-x_j\|^24 ), eqn-weight

where \|x_i-x_j\| stands for the Euclidean distance between points x_i and x_j and formula is a parameter related to the Gaussian kernel [@belkin2008towards]. The adjacency matrix A_n ^n n can be written as [ A_n]_ij=w_ij for 1 i,j n. Thus, the graph Laplacian associated with this graph can be written as L^ _n = diag( A_n 1)- A_n

with [ L^ _n]_ij = - w_ij if i j and [ L^ _n]_ii = _k=1^n w_ik [@merris1995survey].

To discretize manifold signals f L^2( M) on the sampled manifold, we define a uniform sampling operator P_n: L^2( M) L^2( G_n) yielding signals f L^2( G_n) defined explicitly as

f = P_n f with f(x_i) = f(x_i), x_i X. eqn-sampling

This indicates that f shares the function values of the manifold signal f at the sample points X. Seeing the graph Laplacian as an operator acting on f: X, we can write the diffusion operation on each point x explicitly as

L^ _n f(x_i) = _j=1^n w_ij ( f(x_i) - f(x_j) ) , i = 1,2, n. eqn-graph_laplacian

It can be seen that this formulation can extend to a continuous manifold signal f, which we denote as

L^ _n f(x) = 1n 1 (4 )^d/2 _j=1^n ( f(x) -f(x_j) ) e^- \|x-x_j\|^24 , \; x M. eqn-discrete_laplacian

If we further extend the set of sample points from X to all the points on the manifold, we finally get the functional approximation of the graph Laplacian,

L^ f(x) = 1n 1 (4 )^d/2 _ M ( f(x) -f(y) ) e^- \|x-y \|^24 d (y), eqn-functional_laplacian

which operates on all x M.

### Graph Laplacian approximation of the LB operator

We first demonstrate the consistency of the discrete graph Laplacians defined in \eqrefeqn:discrete_laplacian when operating on the eigenfunctions _i L^2( M) of the LB operator L. The quality of the approximation given by the discrete Laplace operator on the sampled manifold is quantified by the following non-asymptotic result.

@theorem #thm-operator-diff Theorem
  Let M ^ N be a compact smooth differentiable d-dimensional manifold with LB operator L, whose spectrum is given by \ _i, _i\_i=1^, and assume _i C( M). Let G_n be the discrete graph connecting points \x_1, x_2, ,x_n\ sampled uniformly and independently at random from M, with edge weights as in \eqrefeqn:weight and = (n)> n^-1/(d+4). Then, it holds

  | L_n^ _i(x)- L _i(x)| (C_1 (1/ )2n +C_2 ) _i^ d+24,

  with probability at least 1-. The constants C_1, C_2 depend on the volume of the manifold.

@proof
  See Appendix [app-operator].

  This theorem provides a point-wise upper bound for the error incurred when using the discrete graph Laplacian to approximate the LB operator operating on the eigenfunctions of L. We can see that this bound is not only related to the number of sampling points n, but also grows with the corresponding eigenvalue _i. This makes sense considering that higher eigenvalues correspond to eigenfunctions with high oscillation [@shi2010gradient].

  Based on this approximation result, we can further derive a non-asymptotic approximation bound relating the spectra of the graph Laplacian and the LB operator using the Davis-Khan theorem [@yu2015useful]. This result, stated in Theorem [#thm-converge-spectrum], will allows us to analyze the approximation of a manifold filter by a graph filter through their spectral representations.

@theorem #thm-converge-spectrum Theorem
  Let M ^ N be a compact smooth differentiable d-dimensional manifold with LB operator L whose spectrum is given by \ _i, _i\_i=1^. Let L_n^ be a discrete graph Laplacian defined as in \eqrefeqn:discrete_laplacian with \x_1, x_2, ,x_n\ sampled uniformly and independently at random from M whose spectrum is given by \ _i,n^ , _i,n^ \_i=1^n. Fix K N and asumme that n is sufficiently large so that = (n)> n^-1/(d+4). Then, with probability at least 1-2e^-n, we have

  | _i- _i,n^ | _1 , \|a_i _i,n^ - _i\| _2 ,

  with a_i=\-1,1\ for all i<K. The constants _1, _2 depend on _K, the eigengap of L i.e., = _1 i K\ _i- _i-1, _i+1- _i\, d and the volume of M.

@proof
  See Appendix [app-spectrum].

### Graph filtering approximation of manifold filtering

Equipped with theoretical approximation results for both the eigenvalues and eigenfunctions of the Laplacian operators, we can now prove that graph filters can approximate manifold filters well in the spectral domain. We first show that we can generalize the definition of manifold convolutional filters to sampled manifolds using the same impulse response h.

From the definition in \eqrefeqn:convolution-conti, recall that the manifold filter is parametric on the LB operator when the impulse response h(t) is fixed. By replacing the LB operator with the discrete graph Laplacian defined in \eqrefeqn:discrete_laplacian, we can then obtain a graph convolutional filter

g = _0^ h(t) e^-t L_n^ f dt = h( L_n^ ) f, g, f ^n.

This can be seen as a <i>continuous-time</i> graph filtering process, different from the <i>discrete-time</i> graph filtering process h_ G in \eqrefeqn:graph_convolution, where the exponential term e^- L_n^ can be seen as the graph shift operator. The frequency representation of this graph filter can be written as

g = _i=1^n h( _i,n^ ) f, _i,n^ _L^2( G_n) _i,n^ ,

which reveals the full dependency on the eigendecomposition of L_n^. Thus, we can relate graph filtering and manifold filtering using the spectral approximation results for the graph Laplacian and LB operator presented in Theorem [#thm-converge-spectrum].

Unlike the finite spectrum of the graph Laplacian, the LB operator L possesses an infinite spectrum. We consider Weyl's law [@arendt2009weyl] when analyzing the spectral properties of L. This classical result states that the eigenvalues _i of L grow in the order of i^2/d. Therefore, the difference between neighboring eigenvalues becomes quite small in the high frequency spectrum, i.e., large eigenvalues accumulate. Leveraging this fact, we can use a partition strategy to separate the spectrum into finite groups as in Definition [#def-alpha-spectrum].

@definition #def-alpha-spectrum Definition
  [@wang2021stability] (formula-separated spectrum) The formula-separated spectrum of LB operator L is defined as the partition _1( ) _N( ) such that _i _k( ) and _j _l( ), k l, satisfying | _i - _j| >.

  The following defined formula-FDT filter allows obtaining the formula-separated spectrum as in Definition [#def-alpha-spectrum].

@definition #def-alpha-filter Definition
  [@wang2021stability] (formula-FDT filter) The formula-frequency difference threshold (formula-FDT) filter is defined as a filter h( L) whose frequency response satisfies

  | h( _i)- h( _j)| _k for all _i, _j _k( ) eq-fdt-filter

  with _k for k=1, ,N.

  To derive an approximation bound, we will also need the manifold filter to have a Lipschitz frequency response as in Definition [#def-lipschitz].

@definition #def-lipschitz Lipschitz filter
  A filter is A_h-Lispchitz if its frequency response is Lipschitz continuous with Lipschitz constant A_h,

  | h(a)- h(b)| A_h |a-b| for all a,b (0, ) .

  Equipped with the above requirements for the filter frequency response, we can finally establish the upper bound on the manifold filter approximation error on the sampled manifold.

@theorem #thm-converge-MNN Theorem
  Let X=\x_1, x_2,...x_n\ be a set of n points sampled by an operator P_n \eqrefeqn:sampling from a d-dimensional manifold M ^N. Let G_n be a discrete graph approximation of M constructed from X with weight values as in \eqrefeqn:weight with = (n) n^-1/(d+4). Let h( ) be the convolutional filter parameterized by the LB operator L of the manifold M \eqrefeqn:convolution-conti or by the discrete graph Laplacian operator L_n^ of the graph G_n. Under the assumption that the frequency response of filter h is Lipschitz continuous and formula-FDT with ^2 and = _2' /, with probability at least 1-2n^-2 it holds that

  & \| h( L_n^ ) P_n f - P_n h( L)f\|_L^2( G_n)\\& ( N _2' +A_h _1 ) +C_gc nn

  where N is the partition size of formula-FDT filter and C_gc is related with d and the volume of M.

@proof
  See Appendix [app-nn].

  From this theorem, we see that if we take = n^-1/(d+4), the difference between filtering on the manifold and the sampled manifold is in the order of O(n^-1/(2d+8)). Thus, with a large enough number of sampling points, this approximation provides a good accuracy with high probability. This provides a formal theoretical guarantee for the ability of graph filters to approximate manifold filters on sampled manifolds, enabling approximate linear information processing on continuous non-Euclidean domains.

## Numerical experiments

We consider a problem of automatic navigation control of an agent [@cervino2022learning]. We intend to control an agent to find a path to the goal without colliding to obstacles. We sample grid points over the free space which means avoiding the obstacle areas to construct a graph structure. We generate four trajectories with Dijkstra's shortest path algorithm leading a starting point to the goal. Each point along the trajectory is labeled with the direction of the velocity. The adjacency matrix can be calculated based on the weight value defined in \eqrefeqn:weight with the Euclidean distance between each two points. We note that if the direct path between two points goes through the obstacles, we set the distance between them as infinity, i.e. the weight value as zero, so as to better capture the geometric structure. The input graph signal is the position of the nodes and the output of the graph filter is the direction of this node leading to the goal. We construct a one-layer and two-layer graph filters with 5 filter taps in each layer. We train all the architectures for 30,000 epochs with SGD optimizer with the learning rate set as 0.0002. The performance of the learned graph filter is testified by randomly generating 100 starting points and computing the trajectories. If the trajectory can reach the goal without colliding into the obstacles, the trajectory is marked as "success".

@panels #fig-400nodes Graph filtering performance with n=413
  figures/fig-400nodes-1.png | #fig-400nodes-a Training dataset
  figures/fig-400nodes-2.png | #fig-400nodes-b Learned direction

@panels #fig-1000nodes Graph filtering performance with n=1117
  figures/fig-1000nodes-1.png | #fig-1000nodes-a Training dataset
  figures/fig-1000nodes-2.png | #fig-1000nodes-b Learned direction

We first sample n points uniformly over the free space avoiding the black obstacles as shown in Fig. [fig-train400] (n=413) and Fig. [fig-train1000] (n=1117). In Fig. [fig-train400] and Fig. [fig-train1000], the red stars depicting labeled points as training dataset and the blue arrows attached to the red stars point to the optimal directions leading to the goal. The blue stars depict unlabeled points over the free space. We implement a 1-layer or 2-layer graph filters to learn and estimate the directions for all the unlabeled points. Figure [fig-learned400] and [fig-learned1000] show the learned directions starting from each unlabeled points as the red arrows show using graph filtering. The numbers of successful trajectories within 100 generated testing are shown in Table [#tb-results]. We can see that graph filtering can efficiently learn the potential successful trajectories for unlabeled points based on these sampled manifolds. More sampling points characterize the free space more accurately, which leads to more successful testing trajectories. This is also in accordance with our theoretical result presented in Theorem [#thm-converge-MNN]. Moreover, more layers of filters also learn a more accurate prediction.

@table #tb-results Number of successful trajectories.
  - | n=413 | n=1117
  1-layer graph filter | 74 | 75
  2-layer graph filter | 79 | 84
## Conclusions

In this paper, we introduced manifold convolutional filters defined with the exponential Laplace-Beltrami operator to process geometric data. To access the manifold model, we sample uniformly over the manifold and construct a graph model as a sampled manifold. We first prove the non-asymptotic approximation error bound of discrete graph Laplacian to LB operator in both operator and spectral aspects. By transferring the manifold filtering to the sampled manifold, the approximation of the graph filtering to the manifold filtering can be derived. The non-asymptotic error bound decreases with the number of sampling points growing. The approximation of graph filtering is verified empirically on a navigation control problem over a manifold.

@proof
  Begin with the definition of spectral convolution operators in \eqrefeqn:operator, we can rewrite the norm difference between two outputs as:

  & \| h( L) f - h( L')f \| \\ & = \| _i=1^ h( _i) f, _i _i - _i=1^ h( '_i) f, '_i '_i \|.

  We denote the index of partitions that contain a single eigenvalue as a set K_s and the rest as a set K_m. We can decompose the filter function as h( )=h^(0)( )+ _l K_mh^(l)( ) with

  & h^(0)( ) = \ cc h( )- _l K_mh(C_l) & [ _k( )]_k K_s \\ 0& otherwise \\ . and\\ & h^(l)( ) = \ cc h(C_l) & [ _k( )]_k K_s \\ h( ) & _l( )\\ 0 & otherwise \\ .

  where C_l is some constant in _l( ). We can start by analyzing the output difference of h^(0)( ). With the triangle inequality, the norm difference can then be written as

  & \| _i=1^ h^(0)( _i) f, _i _i - h^(0)( '_i ) f, '_i '_i \| \\ & = \| _i=1^ h^(0)( _i) f, _i _i - h^(0)( _i) f, '_i '_i \\& + h^(0)( _i) f, '_i '_i- h^(0)( '_i) f, '_i '_i \| \\ & \| _i=1^ h^(0)( _i) f, _i _i - h^(0)( _i ) f, '_i '_i \| \\& + \| _i =1^ h^(0)( _i) f, '_i '_i - h^(0)( '_i) f, '_i '_i \| \\ & \| _i=1^ h^(0)( _i)( f, _i _i- f, _i '_i + f, _i '_i \\ & - f, '_i '_i ) \| + \| _i =1^ (h^(0)( _i ) -h^(0)( '_i) ) f, '_i '_i \| \\ & \| _i=1^ h^(0)( _i ) f, _i ( _i - '_i ) \| \ & + \| _i =1^ h^(0)( _i ) f, _i - '_i '_i \|\\& + \| _i=1^ (h^(0)( _i ) -h^(0)( '_i) ) f, '_i '_i \|

  Now we need to include two important lemmas to analyze the influence on eigenvalues and eigenfunctions caused by the perturbation.

  @lemma #lem-eigenvalue_relative Lemma
  The eigenvalues of LB operators L and perturbed L'= L+ E L with \| E\|= satisfy

  | _i- '_i| | _i|, for all i=1,2

  \beginproof[Proof of Lemma lem-eigenvalue_relative] With the assumption that L'= L+ E L, we have

  _i( L + E L)& = _codim T i-1 _ u T, \|u\|=1 ( L+ E L) u, u \\ & = _codim T i-1 _u T, \|u\|=1 ( L u, u + E L u, u )\\ & = _i( L) + _codim T i-1 _u T, \|u\|=1 E L u, u .

  For the second term, we have

  | E L u, u | & | E| | L|u, u = _n | _n( E)|| _n( L)|| _n|^2\\ & _n | _n( E)| _n | _n( L)|| _n|^2 \\ &= \| E\| | L| u,u | L| u,u

  Therefore, we have

  & _i( L+ E L) _i( L) + _codim T i-1 _u T, \|u\|=1 | S| u, u \\ & = _i( L) + | _i( L)|,\\ & _i( L + E L) _i( L) - | _i( L)|,\\ & _i( L)- | _i( L)| _i( L + E L) _i( L) + | _i( L)|,

  which concludes the proof.

  To measure the difference of eigenfunctions, we introduce the Davis-Kahan formula theorem as follows.

@lemma #lem-davis-kahan Davis-Kahan formula Theorem
  Suppose the spectra of operators L and L' are partitioned as formula and formula respectively, with = and =. Then we have

  \|E_ L( )-E_ L'( )\| 2 \|( L'- L)E_ L( )\|d 2 \| L'- L\|d,

  where d satisfies _x ,y |x-y| d and _x ,y |x-y| d.

@proof Proof of Lemma [#lem-davis-kahan]
  See [@seelmann2014notes].

  The first two terms of \eqrefeqn:3 rely on the differences of eigenfunctions, which can be derived with Davis-Kahan Theorem in Lemma [#lem-davis-kahan], the difference of eigenfunctions can be written as

  

  The first term in \eqrefeqn:3 then can be bounded as

  & \| _i=1^ h^(0)( _i ) f, _i ( _i - '_i ) \|\\ & _i=1^ |h^(0)( _i)| | f, _i | \| _i- '_i \| M_s 2d_i \|f\|.

  Because d_i= \ | _i- '_i-1|, | '_i- _i-1|, | '_i+1- _i| , | _i+1- '_i|\, with Lemma lem-eigenvalue_relative implied, we have \begingather |\lambda_i-\lambda'_i-1|\geq | \lambda_i - (1+\epsilon)\lambda_i-1|, |\lambda'_i-\lambda_i-1|\geq |(1-\epsilon)\lambda_i-\lambda_i-1|, |\lambda'_i+1-\lambda_i|\geq | (1-\epsilon)\lambda_i+1-\lambda_i|, | \lambda_i+1-\lambda'_i|\geq |\lambda_i+1-(1+\epsilon)\lambda_i|. \endgather Combine with Lemma lem-eigenvalue_relative and Definition [def-gamma-spectrum], d_i + -:

  |(1- ) _i+1- _i| & | _i- _i+1|\\ &= _i |1- _i+1 _n+ -1 |\\& _i( - + )

  This leads to the bound as

  

  The second term in \eqrefeqn:3 can be bounded as

  & \| _i =1^ h^(0)( _i ) f, _i - '_i '_i \| \\ & _i =1^ |h^(0)( _i)| \| _i - '_i \| \|f\| M_s 2( - + ) \|f\|,

  which similarly results from the fact that |h^(0)( )|<1 and h^(0)( )=0 for [ _k( )]_k K_m. The number of eigenvalues within [ _k( )]_k K_s is denoted as M_s.

  The third term in \eqrefeqn:3 is:

  & \| _i=1^ (h^(0)( _i ) -h^(0)( '_i) ) f, '_i '_i \|^2 \\ & _i=1^ ( B_h | _i|( _i+ _i')/2 )^2 f, '_i ^2 ( 2B_h 2- )^2\|f\|^2,

  with the use of Lemma lem-eigenvalue_relative and Assumption [ass-filter_function].

  Then we need to analyze the output difference of h^(l)( ).

  \\& \| (h(C_l)+ )f -(h(C_l)- )f \| 2 \|f\|,

  Combine the filter function, we could get

  \| h^(0)( L)f + _l K_m h^(l)( L)f - h^(0)( L')f - _l K_m h^(l)( L')f \|\\ & \| h^(0)( L)f- h^(0)( L')f\|+ _l K_m\| h^(l)( L)f- h^(l)( L')f\|\\ & M_s - + \|f\| + 2B_h 2- \|f\| +2(M-M_s) \|f\|

  With formula set as - +, the bound became

  

  We can extend the stability result to the MNN. To bound the output difference \| y- y'\|, we need to write in the form of features of the final layer

  

  The output signal of layer l of MNN ( H, L, f) can be written as

  f_l^p = ( _q=1^F_l-1 h_l^pq( L) f_l-1^q ).

  Similarly, for the perturbed L' the corresponding MNN is ( H, L',f) the output signal can be written as

  f_l^'p = ( _q=1^F_l-1 H_l^pq( L') f_l-1^'q ).

  The difference therefore becomes

  & \| f_l^p - f_l^'p \| \\& = \| ( _q=1^F_l-1 H_l^pq( L) f_l-1^q ) - ( _q=1^F_l-1 H_l^pq( L') f_l-1^'q ) \|.

  With the assumption that formula is normalized Lipschitz, we have

  & \| f_l^p - f_l^'p \| \\& \| _q=1^F_l-1 H_l^pq( L) f_l-1^q - H_l^pq( L') f_l-1^'q \| \\& _q=1^F_l-1 \| H_l^pq( L) f_l-1^q - H_l^pq( L') f_l-1^'q \|.

  By adding and subtracting H_l^pq( L') f_l-1^q from each term, combined with the triangle inequality we can get

  & \| H_l^pq( L) f_l-1^q - H_l^pq( L') f_l-1^'q \| \\ & \| H_l^pq( L) f_l-1^q - H_l^pq( L') f_l-1^q \| \\& + \| H_l^pq( L') f_l-1^q - H_l^pq( L') f_l-1^'q \|

  The first term can be bounded with \eqrefeqn:sta-filter-alpha for absolute perturbations. The second term can be decomposed by Cauchy-Schwartz inequality and non-amplifying of the filter functions as

  

  where we use C_per to represent the terms in \eqrefeqn:sta-filter-alpha for simplicity. To solve this recursion, we need to compute the bound for \|f_l^p\|. By normalized Lipschitz continuity of formula and the fact that (0)=0, we can get

  & _q=1^F_l-1 \|f_l-1^q \| _l'=1^l-1 F_l' _q=1^F_0\| f^q \|.

  Insert this conclusion back to solve the recursion, we can get

  

  Replace l with L we can obtain

  & \| ( H, L,f) - ( H, L',f)\| \\ & _q=1^F_L ( L C_per ( _l'=1^L-1 F_l' ) _q=1^F_0 \|f^q\| ).

  With F_0=F_L=1 and F_l=F for 1 l L-1, then we have

  

  with C_per= 2M - + + 2B2- as the terms in \eqrefeqn:sta-filter-alpha.

## Appendix

## Appendix

### Proof of Theorem [#thm-operator-diff]

We decompose the operator difference between the graph Laplacian and the LB operator with an intermediate term L^, which is the functional approximation defined in \eqrefeqn:functional_laplacian. We first focus on the operator difference between L^ and L. From [@belkin2008towards], we can get the bound as

For the Sobolev norm of eigenfunction _i, according to [@belkin2006convergence] we have

which leads to

For the operator difference between L_n^ and L^ with Hoeffding's inequality as

Therefore, we can claim that with probability at least 1-, we have

| L_n^ _i(x) - L^ _i(x)| 1/ 2n \| _i\|_H^d/2+1.

Combining \eqrefeqn:Lepsilon-L and \eqrefeqn:Lnepsilon-Lepsilon with triangle inequality, we can get the conclusion in Theorem [#thm-operator-diff].

### Proof of Theorem [#thm-converge-spectrum]

We first import two lemmas to help prove the spectral properties.

@lemma #lem-conv_eigenfunction Lemma
  Let A, B be self-adjoint operators with \ _i( A), u_i\_i=1^ and \ _i( B), w_i\_i=1^ as the corresponding spectrum. Let Pr_ w_i be the orthogonal projection operation onto the subspace generated by w_i. Then we have

  \|a_i u_i- w_i\| 2\| u_i-Pr_ w_i u_i\| 2\| B u_i- A u_i\| _j i | _j( B)- _i( A)|.

@proof
  The first inequality is directly from [@von2008consistency]. Let Pr^ _ w_i be the orthogonal projection onto the complement of the subspace generated by w_i. Then we have

  \| u_i - Pr_ w_i u_i\|=\|Pr_ w_i^ u_i\|= \| _j i u_i, w_j w_j \|.

  Therefore, we have

  &\|Pr_ w_i^ B u_i - Pr_ w_i^ A u_i\| \\ & = \| _j i B u_i, w_j w_j - _j i A u_i, w_j w_j \|\\ &= \| u_i, B w_j w_j - _j i _i( A) u_i, w_j w_j \|\\ &= \| _j i( _i( B)- _i( A)) u_i, w_j w_j \|\\ & _j i | _i( B)- _i( A) | \| _j i u_i, w_j w_j \| \\ &= _j i | _i( B)- _i( A) | \| u_i -Pr_ w_i u_i \|,

  together with \| B u_i - A u_i \| \|Pr_ w_i^ B u_i - Pr_ w_i^ A u_i\|. We can conclude the proof.

  The following lemma is adapted from [@dunson2021spectral]

@lemma #lem-conv_eigenvalue Lemma
  Let A, B be self-adjoint operators with \ _i( A), u_i\_i=1^ and \ _i( B), w_i\_i=1^ as the corresponding spectrum. Then we have

  | _i( A)- _i( B)|= ( A- B) u_i, w_i | u_i, w_i | \|( A- B) u_i\|| u_i, w_i |

  With the above lemmas and our proposed Theorem [#thm-operator-diff], which includes the operator difference, we can prove Theorem [#thm-converge-spectrum]. We first fix some K N, wich provides an upper bound for _i _K for all 1 i K. By taking the probability 1-n^-2 and = n^-1/(d+4), we can conclude that the operator difference in Theorem [#thm-operator-diff] can be bounded with order O( ), with the constant scaling with _K^ d+24. Combine with Lemma [#lem-conv_eigenfunction] and theta = _1 j i K | _j- _i,n^ |, we can get

  

  where we denote the constant as _1 to include the effects of K, the eigengap and the volume of M.

  This upper bound of the eigenfunction difference leads to | u_i, w_i | 1- _1/2 1. Combining with Lemma [#lem-conv_eigenvalue], the difference of the eigenvalues can also be bounded in the order of O( ).

### Proof of Theorem [#thm-converge-MNN]

We first write out the filter representation as

& \| h( L_n^ ) P_n f - P_n h( L) f\|\\ & \| _i=1^ h( _i,n^ ) P_nf, _i,n^ _ G_n _i^n - _i=1^ h( _i) f, _i _ M P_n _i \|

We decompose the formula-FDT filter function as h( )=h^(0)( )+ _l K_mh^(l)( ) as

& h^(0)( ) = \ cc h( )- _l K_m h(C_l) & [ _k( )]_k K_s \\ 0& otherwise \\ . \\ & h^(l)( ) = \ cc h(C_l) & [ _k( )]_k K_s \\ h( ) & _l( )\\ 0 & otherwise \\ .

With the triangle inequality, we start by analyzing the output difference of h^(0)( ) as

& \| _i=1^N_s h^(0)( _i^n) P_nf, _i^n _ G_n _i^n - _i=1^N_s h^(0)( _i) f, _i _ M P_n _i \| \\ & \| _i=1^N_s (h^(0)( _i^n)- h^(0)( _i) ) P_nf, _i^n _ G_n _i^n \| \\ & + \| _i=1^N_s h^(0)( _i) ( P_n f, _i^n _ G_n _i^n - f, _i _ M P_n _i ) \|.

The first term in \eqrefeqn:conv-1 can be bounded by leveraging the A_h-Lipschitz continuity of the frequency response. From the eigenvalue difference in Theorem [#thm-converge-spectrum], we can claim that for each eigenvalue _i _K, we have \begingather |\lambda_i,n^\epsilon-\lambda_i|\leq \Omega_1\sqrt\epsilon. \endgather The first term is bounded as

& \| _i=1^N_s (h^(0)( _i^n) - h^(0)( _i)) P_n f, _i^n _ G_n _i^n \|\\ & _i=1^N_s |h^(0)( _i^n)-h^(0)( _i)| | P_n f, _i^n _ G_n| \| _i^n\|\\ & _i=1^N_s A_h | _i^n- _i| \| P_n f\| \| _i^n \|^2 N_s A_h _1 .

The second term in \eqrefeqn:conv-1 can be bounded combined with the convergence of eigenfunctions in \eqrefeqn:eigenfunction as

& \| _i=1^N_s h^(0)( _i) ( P_nf, _i^n _ G_n _i^n - f, _i _ M P_n _i ) \|\\ & \| _i=1^N_s h^(0)( _i) ( P_n f, _i^n _ G_n _i^n - P_nf, _i^n _ G_n P_n _i ) \|\\ &+ \| _i=1^N_s h^(0)( _i) ( P_n f, _i^n _ G_n P_n _i - f, _i _ M P_n _i ) \|

From the convergence stated in Theorem [#thm-converge-spectrum], we have \begingather \|a_i \bm\phi_i,n^\epsilon-\bm\phi_i\|\leq \Omega_2 \sqrt\epsilon, \endgather Therefore, the first term in \eqrefeqn:term1 can be bounded as

& \| _i=1^N_s h^(0)( _i) ( P_n f, _i^n _ G_n _i^n - P_nf, _i^n _ M P_n _i ) \|\\ & _i=1^N_s \| P_n f\|\| _i^n - P_n _i\| N_s _2 .

The last equation comes from the definition of norm in L^2( G_n). The second term in \eqrefeqn:term1 can be written as

& \| _i=1^N_s h^(0)( _i^n) ( P_n f, _i^n _ G_n P_n _i - f, _i _ M P_n _i ) \| \\ & _i=1^N_s |h^(0)( _i^n)| | P_n f, _i^n _ G_n - f, _i _ M |\| P_n _i\|.

Because \x_1, x_2, ,x_n\ is a set of uniform sampled points from M, based on Theorem 19 in [@von2008consistency] we can claim that

Taking into consider the boundedness of frequency response |h^(0)( )| 1 and the bounded energy \| P_n _i\|. Therefore, we have

& \| _i=1^N_s h( _i^n) ( P_n f, _i^n _ G_n - f, _i _ M ) P_n _i \|= O ( nn ).

Combining the above results, we can bound the output difference of h^(0). Then we need to analyze the output difference of h^(l)( ) and bound this as

\\& \| ( h(C_l)+ ) P_n f - ( h(C_l)- ) P_nf \| 2 \| P_nf\|,

where h^(l)( L) and h^(l)( L_n) are filters with filter function h^(l)( ) on the LB operator L and graph Laplacian L_n respectively. Combining the filter functions, we can write

\| P_n h^(0)( L)f + P_n _l K_m h^(l)( L)f -\\& h^(0)( L_n) P_n f - _l K_m h^(l)( L_n) P f \|\\ & \| P_n h^(0)( L)f- h^(0)( L_n) P_n f\|+\\ & _l K_m\| P_n h^(l)( L)f- h^(l)( L_n) P_nf\|.

Above all, we can claim that

