@import figures
@import tables
@import listings
@article

# Glivenko–Cantelli for f-Divergence
@author Haoming Wang
@author Lek-Heng Lim
@abstract We extend the celebrated Glivenko–Cantelli theorem, sometimes called the fundamental theorem of statistics, from its standard setting of total variation distance to all f-divergences. A key obstacle in this endeavor is to define f-divergence on a subcollection of a  -algebra that forms a  -system but not a  -subalgebra. This is a side contribution of our work. We will show that this notion of f-divergence on the  -system of rays preserves nearly all known properties of standard f-divergence, yields a novel integral representation of the Kolmogorov–Smirnov distance, and has a Glivenko–Cantelli theorem. We will also discuss the prospects of a Vapnik–Chervonenkis theory for f-divergence.
@keywords probability measures, Kolmogorov–Smirnov distance, total variation distance, f-divergence, Glivenko–Cantelli theorem

## Introduction

The Glivenko–Cantelli theorem [@glivenko1933; @cantelli1933] is a cornerstone of empirical process theory. It is likely the best known statement regarding the asymptotic behavior of stochastic processes formed by empirical measures [@Dudley2024]. It is also crucial in nonparametric statistics and forms the basis for statistical consistency in many estimation problems [@Dudley2024]. In the Kolmogorov–Smirnov test, the theorem ensures that the test statistic has desirable asymptotic properties [@Shorack2009]. In statistical resampling methods like the bootstrap, it guarantees that the empirical distribution derived from resampled data will approximate the true distribution as the number of samples grows [@Efron1993]. Because of its many central roles, the Glivenko–Cantelli theorem is often called the fundamental theorem of statistics [@Taylor1997; @Henze2024; @Dehling2011; @Schumacher2017].

In machine learning, the Glivenko–Cantelli theorem can be extended to the Vapnik–Chervonenkis theorem [@VapnikChervonenkis1971], also known as the fundamental theorem of learning theory [@shalev2014]. It is used to show the consistency of the principle of empirical risk minimization (ERM) [@Vapnik1998] and to derive bounds on generalization error by ensuring the difference between empirical and true distributions diminishes with larger samples, aiding in over-fitting control [@Bousquet2002].

Given its pivotal role in both statistics and machine learning, it is surprising that the Glivenko–Cantelli theorem is somewhat limited in scope—it only works with the  less i greater total variation norm less /i greater  restricted to a Glivenko–Cantelli class. Modern AI applications, on the other hand, have ushered in a plethora of alternative distances between two probability distributions   and  , most of them easier to compute than the total variation norm. The most prominent of these are the f-divergences

where g is the Radon–Nikodym derivative with  {d} (x)= g(x) ,  {d} (x). The total variation norm is itself an f-divergence with f(t) =   t - 1  /2 but many other f-divergence with yet other f's have played a prominent role in important AI applications recently. In [@KL-kingma2014], the Kullback–Leibler (KL) divergence is used to regularize the posterior distribution in the Variational Autoencoder (VAE), aligning it with a chosen prior. In [@JS-goodfellow2014], Generative Adversarial Networks (GANs) are trained by minimizing the Jensen–Shannon (JS) divergence between the model and real data distributions. In [@Renyi-li2016], R 'enyi  -divergences provide a smooth interpolation from the evidence lower bound to the log marginal likelihood that is controlled by the parameter  . The goal of our article is to generalize the Glivenko–Cantelli theorem to any f-divergence, restricted to a Glivenko–Cantelli class defined with respect to this f-divergence.

At this point, one may wonder about Wasserstein metrics, another class of distances between probability distributions that rivals f-divergences in importance and popularity. But as was shown in [@bolley2007; @liu2019], there is no equivalent of Glivenko–Cantelli theorem for p-Wasserstein metric. Such a result will always be trivial as the "Glivenko–Cantelli class" with respect to any p-Wasserstein metric is just the entire Borel  -algebra: see [@bolley2007] for p   [1, ) and [@liu2019] for p =  . On the other hand, the main contribution of our article shows that there is a natural, nontrivial generalization of the Glivenko–Cantelli theorem to f-divergences of which the special case f(t) =   t - 1  /2 gives us the classical Glivenko–Cantelli theorem.

We remind the reader of this classical version, taking the opportunity to set notations, define basic notions, and establish some facts for later use. Let ( , ,P) be a probability space and X :      {R} be a random variable. Let   be the distribution of X, i.e., the pushforward measure of P by X. Thus   is a probability measure on the real Borel space ( {R}, {B}). For X_1,  , X_n    independent and identically distributed random variables on the probability space ( {R}, {B}, ), the  less i greater empirical distribution less /i greater  is the random measure

defined for any A  {B} and    . For a fixed    ,  _n( , ) is a probability measure on ( {R}, {B}); and for a fixed A  {B},  _n(A)    _n(A, ) is a random variable on  .

As is well known, the strong law of large number states that as n    ,

The Glivenko–Cantelli theorem may be viewed as an attempt to replace the qualifier "for each fixed A" by "for all A    {C}" where  {C} is an appropriately chosen class of subsets of   called a Glivenko–Cantelli class [@Shorack2009], while maintaining the property that as n    ,

The following example shows that one cannot simply take  {C} =  {B}, the Borel  -algebra.

## Statement
  Let   be the standard Gaussian distribution. Let X_1,  , X_n    be independent and identically distributed random variables with realizations x_1, ,x_n. If A= {x_1, , x_n }  {B}, then  _n(A)=1 but  (A)=0. Thus  _{A  {B}} ( _n(A)- (A) ) = 1 for all n and  {B} is not a Glivenko–Cantelli class.

  One might think that  {B} is too big but even if we choose a much smaller  {C}, it could still fail to be a Glivenko–Cantelli class, as the following example from [@Shortt1984] shows.

## Statement
  Let   be the uniform measure on [0,1] and  {C} be the collection of all finite subset of [0,1]. Let X_1,  , X_n    be independent and identically distributed random variables with realizations x_1, ,x_n. If A =  {x_1, , x_n }  {C}, then  _n(C)=1 but  (C)=0. Thus  _{A  {C}} ( _n(A)- (A) ) = 1 for all n and  {C} is not a Glivenko–Cantelli class.

  So the existence of (nontrivial) Glivenko–Cantelli classes is not obvious. The Glivenko–Cantelli theorem shows that they indeed exists, with the class of rays the original [@glivenko1933; @cantelli1933] and best known example.

## Statement
  The class of  less i greater open rays less /i greater  and the class of  less i greater closed rays less /i greater  are

   
   {R}_{ {o}}= {(- ,a): a  {R} }  { ,  {R} },  
   {R}_{ {c}}= {(- ,a]: a  {R} }  { ,  {R} }
   

  respectively. Their union is the class of  less i greater rays less /i greater , denoted

   
   {R} =  {R}_{ {c}}   {R}_{ {o}}.
   

  These are all  -systems [@Dynkin1965] but not  -algebras. In this article, we restrict ourselves to "left" rays, i.e., where the left-end point of the interval is always - . In topology,  {R}_{ {o}} is called the left-ray topology or left-order topology.

  Glivenko [@glivenko1933] showed that  {R}_{ {c}} is a Glivenko–Cantelli class whereas Cantelli [@cantelli1933] showed that  {R}_{ {o}} is a Glivenko–Cantelli class but we will soon see that it makes no difference whether we use  {R}_{ {c}},  {R}_{ {o}}, or  {R}; all three statements are equivalent. Obviously, the name "Glivenko–Cantelli class" came about much later [@Shorack2009], earlier statements of the result were more of the following form:

## Statement
  Let   be a Borel probability measure and  _n be the corresponding empirical measure, n    {N}. Then, almost surely,

   
   _{A  {R}} ,  (  _n(A)- (A)  )   0.  {eq-1}
   

  There is no substantive difference if we instead use  {R}_{ {o}} or  {R}_{ {c}} in place of  {R} in Theorem [thm-GC] as

  

  for any probability measures   and   on ( {R}, {B}), a fact that follows easily from the continuity of probability measures. The common value in  :KS defines a distance between probability measures called the Kolmogorov–Smirnov distance, although it is usually defined in terms of  {R}_{ {c}} [@kelbert2023].

  The  less i greater total variation distance less /i greater  is defined by

  

  So the Kolmogorov–Smirnov distance is just the total variation distance "restricted" to  {R}    {B}, i.e., a partial variation over a smaller class of sets than the full Borel  -algebra. As we have alluded to earlier, the total variation is an example of f-divergence, an extensive class of distance between probability measures. Note that whether we take absolute values or not in  :tv makes no difference to the value because A   {B} iff A^ {c}    {B}. Throughout this article, an integral sign   unadorned with upper and lower limits is taken to mean  _{ {R}}.

## Statement
  Let f :  {R}    {R} be a continuous convex function with f(1)=0. Let   and   be probability measures on ( {R}, {B}) be such that     , i.e.,   is absolutely continuous with respect to  , so that we may speak of Radon–Nikodym derivative  {d}  /  {d} . Then the f-divergence [@renyi1961; @Csiszar1964; @Morimoto1963; @Ali1966] between   and   is given by

   
   {D}_f(     ) =   f ( { {d} }{ {d} } ) , {d} .  {eq-f}
   

  Different choices of f yield various well-known divergences, including Kullback–Leibler [@Bishop2006], Le Cam [@LeCam1986], Jensen–Shannon [@Lin1991], Jeffreys [@Jeffreys1998], Chernoff [@Chernoff1952], Pearson  ^2 [@Pearson1992], Hellinger squared [@Hellinger1909], exponential [@Stanislav2017], and alpha–beta [@Eguchi1985] divergences, and so on. For f(t)=  t-1   /2, we get [@Tsybakov2009]:

  

  the total variation distance. To obtain a Glivenko–Cantelli theorem for an arbitrary f-divergence, we first need an analog of Kolmogorov–Smirnov distance corresponding to an f-divergence.

## Statement
  Is there a notion of f-divergence over  {R} for general f that (a) reduces to the Kolmogorov–Smirnov distance in  :KS when f(t)=  t-1   /2; and (b) reduces to the standard f-divergence in  :f when  {R} is replaced by  {B}?

  The answer to Question [ques-1] is yes, provided by what we will call an f-divergence over  {R} and denoted  {D}_f^ {R}(     ). We will establish the existence of f-divergence over  {R} in Section [sec-Rfdiv] and develop some of its properties in Section [sec-ineq], showing in particular that this new notion preserves some of the best-known relations between different f-divergences. In Section [sec-GC], we will prove the result claimed in the title of our article, namely,  {D}_f^ {R}( _n    ) converges to zero almost surely. Note that when f(t)=  t-1   /2, this reduces to the Glivenko–Cantelli theorem in Theorem [thm-GC].

  As we will see, it takes some effort to establish the notion of f-divergence over  {R}. For the total variation distance, getting from  :tv to  :KS is a matter of simply replacing  {B} by  {R}. But for general f-divergence,  {B} does not even appear directly in  :f and it is no longer a matter of simply replacing  {B} by  {R}. Indeed we know of no straightforward answer to Question [ques-1].

  In particular, we emphasize that the groundbreaking work of Vapnik and Chervonenkis [@VapnikChervonenkis1971] sheds no light on whether the Glivenko–Cantelli theorem remains true when total variation distance is replaced by an f-divergence. They showed that if the vc-dimension of a class  {C}    , i.e., the maximum number of points that  {C} can shatter, is finite, then  {C} is a Glivenko–Cantelli class, i.e.,  _{A  {C}} ( _n(A)- (A) )  0 almost surely. More generally, existing Vapnik–Chervonenkis theory is still cast entirely in terms of the total variation distance [@Vapnik1998]. Indeed, our work in this article suggests that a "Vapnik–Chervonenkis theory for f-divergence" is likely within reach. We will establish some initial results in Section [sec-VC].

  Lastly, readers familiar with Choquet integrals [@choquet1953; @Denneberg1994] may think that it provides a plausible answer to Question [ques-1], as we did initially; we will explain why it does not in Section [sec-cho].

## Notations and terminologies

### Functions

We reserve the letter f for f-divergence in this article. Other functions will be denoted g, h,  ,  . Depending on context, the notation X_k  X could mean an increasing sequence X_1   X_2       X_k    {R} converging to a real value X    {R} or a nested sequence of sets X_1   X_2       X_k    {R} converging to a set X    {R}. Similarly for X_k  X.

We write    ,    ,  _p for the L^p-norm for all p   [1, ] except p = 2. The L^2-norm will just be denoted as    ,    ,  . We write L^2( )   L^2( {R}, {B}, ) for the space of measurable functions with finite L^2-norm and

 
L^2_{ +} ( )   {g  L^2( ): g  0 }
 

for the cone of functions nonnegative almost everywhere. As usual, by "function" we mean an equivalence class of functions that differ at most on a measure-zero set and conditions like "h   g" will always be in the almost everywhere sense without specification. On the other hand, we will specify the measure every time since we often have to deal with multiple measures.

Composition of functions will always be denoted by   and pointwise product of real-valued functions will be denoted by   if necessary for emphasis or otherwise left unmarked.

Let     M  L^2( ) be a closed convex subset. The  less i greater metric projection less /i greater  onto M is the operator  {proj}_M: L^2( )   L^2( ) that takes g   L^2( ) to the closest point g_*   M, i.e.,   g - g_*   =  _{h   M}   h - g  . The existence and uniqueness of g_* is guaranteed by the conditions on M and so  {proj}_M is well-defined. It is also well-known that  {proj}_M is continuous [@Alimov2021].

### Sequences

We will remind the readers of the three notions of convergence used in our article: For a sequence of measurable functions g_n converging to g in L^2( ). The convergence is said to be (i)  -almost surely if g_n converges to g pointwise except on a  -null set; (ii) in  -measure if  _{n  }  (  g_n-g   greater  )=0 for all   greater 0; (iii) in L^2-norm if   g_n-g     0. The following lemma, adapted from [@Cohn2013], summarizes the relations between them.

## Statement
  Let   be a Borel probability measure.

  If g_n  g in L^2-norm, then g_n  g in  -measure.
  If g_n  g in  -measure, then there is a subsequence (g_{n_k}) such that g_{n_k}  g almost surely.
  If g_n  g almost surely and there exists g  L^2( ) that dominates g_n, then g_n  g in L^2-norm.

  We will also need an observation that follows from     g_n-g , {d}         g_n-g   , {d}    (   (g_n-g)^p , {d}  )^{1/p}.

## Statement
  Let g_n  L^p( ). If g_n  g in L^p-norm for some 1  p less  , then

   
    g , {d}  = _{n  }   g_n  , {d} .
   

### Measures

We write 2^  for the power set of  . A collection of subsets  {E}   2^  is called a   -system if it is closed under finite intersections [@Dynkin1965]. The following results from [@Cohn2013] and [@Schilling2017] are reproduced here for easy reference.

## Statement
  Let  ,  be finite measures on ( , ) such that  ( )= ( ). If  {A} is a  -system that generates   and  (A)= (A) for any A   {A}, then  = .

## Statement
  Let g:X  Y be any function and  {E}  2^Y. Then  (g^{-1}( {E}))=g^{-1}( ( {E})).

  Whenever we write  {d}  /  {d} , we implicitly assume that      .

## f-divergence over rays

The goal of this section is to resolve Question [ques-1] in the affirmative. The answer is an analogue of f-divergence with respect to the class of rays  {R} that we will call the f-divergence over  {R}. This appears only at the end of this section in Definition [def-Rfdiv]. It will take the groundwork developed over the course of the whole section before we can show that the notion is indeed well-defined. There are two milestones to watch for: We will see in Theorem [thm-main-theorem] that the construction of such a divergence would work for any class  {C}    {B} that satisfies a certain "Radon–Nikodym property." We will see in Corollary [cor-RNP], which follows from Theorem [thm-key-lemma], that  {C} =  {R} has this property.

We begin by establishing some basic properties related to  {R}. Throughout this section,   denotes a Borel probability measure on ( {R}, {B}).

## Statement
  The set

   
  G( {R})     {g  L^2( ) :  { g greater r  }    {R}  { for all } r  {R}  }  {eq-GR}
   

  is a closed convex cone in L^2( ) comprising all nonincreasing functions in L^2( ).

## Proof
  We first show that  G( {R}) is exactly the set of nonincreasing L^2-functions. Let g be such a function and let r  {R}. Set a=  {x:g(x) greater r }. Any x   {g greater r } has x  a so  {g greater r }  (- ,a]. If there is an x less a with g(x)  r, then there must be some y greater x with g(y) greater r  g(x). This contradicts the assumption that g is nonincreasing. Hence ( ,a)   {g greater r }  (- ,a]. It follows that  {g greater r }  {R} and so g  G( {R}). Conversely, let g  G( {R}). Suppose we have x less y with g(x) less g(y). Then there is some a with (- ,a)   {g greater g(x) }  (- ,a]. Since g(y) greater g(x), it follows that y  {g greater g(x) }, and so x less y less a. Consequently, x  {g greater g(x) }, i.e., g(x) greater g(x), a contradiction. Hence g must be nonincreasing.

  G( {R}) is a closed convex cone because nonnegative linear combinations or L^2-limits of nonincreasing functions remain nonincreasing. The former is routine. The latter follows from Lemma [lem-modes-of-cvg]: A sequence (g_n) of nonincreasing functions with   g_n-g     0 must also converge in  -measure. So there is a subsequence (g_{n_k}) that converges to g almost surely. So there is a null set A where  _{k  }g_{n_k}(x)=g(x) for all x   A. Since each g_{n_k} is nonincreasing, g is almost surely nonincreasing.

  An immediate consequence of Proposition [prop-FR] is that  G( {R}) has a well-defined metric projection. For a given g   L^2( ), finding  {proj}_{ G( {R})} g is equivalent to finding the nearest nonincreasing function to g in L^2-norm.

## Statement
  A collection  {A_1,  , A_n } is called an  less i greater ordered partition less /i greater  of  {R} if it satisfies the following conditions:

  disjoint: A_i  A_j=  for any i  j;
  cover: A_1       A_n = {R};
  ordered:   A_i    A_j for each i  j.

  An  less i greater ordered simple function less /i greater  h: {R}   {R} is a simple function defined on an ordered partition  {A_1,  , A_n }.

  It is well-known that any g  L^2_{ +} ( ) can be approximated to arbitrary accuracy by an increasing sequence of nonnegative simple functions (h_n). We will show in Corollary [cor-2.7] that h_n can be chosen to be ordered simple functions.

## Statement
  If g  L^2_{ +} ( ) is almost surely continuous, then there exists a monotone increasing sequence of nonnegative ordered simple functions (h_n) that converges pointwise to g almost surely.

## Proof
  Define the ordered partition

   
   {P}_n     { [ {nk}{2^n},  {n(k+1)}{2^n} ): k=-2^n, -2^n+1,  , 2^n-1  }    {(- ,-n), [n, )  }
   

  and the ordered simple function h_n= _{A   {P}_n}  _{x  A} g(x) 1_A. Since g is almost surely continuous, we can find a null set S such that for any    greater  0 and x    {R}   S, there exist n    {N} and A    {P}_n with x   A   B_ (x). Consequently,

   
   _{y  B_ (x)}g(y)   _{y  A}g(y)=h_n(x)  g(x),
   

  where  _{y  B_ (x)}g(y)  g(x) as    0 since g is continuous on  {R}  S. Therefore, h_n(x)  g(x) almost surely as n  . For any n   m, we have A  B for any A  {P}_m and B  {P}_n; so h_n(x)  h_m(x) for all x  {R}.

  In Proposition [prop-gf], h_n is dominated by g; so we also have h_n  g in L^2-norm by Lemma [lem-modes-of-cvg]. The almost sure continuity in Proposition [prop-gf] may sometimes be overly restrictive. We derive an alternative version without this requirement.

## Statement
  Let g  L^2_{ +} ( ). Then there exists a sequence of bounded ordered simple functions (h_n) that converges to g in L^2-norm and almost surely.

## Proof
  Given that the space of continuous functions with compact support C_{ {c}}( {R}) is dense in L^2( ) [@Hunter2001], there is a continuous function   with compact support that approximates g to accuracy   g-     less  /2 for any   greater 0. On the other hand, the continuous function   is in L^2( ); so by Proposition [prop-gf] there is an ordered simple function h that approximates it to accuracy    - h   less  /2. Hence   h - g   less  . This shows that for any g  L^2_{ +} ( ), there exists a sequence of ordered simple function h_n such that h_n  g in L^2-norm. By passing through a subsequence if necessary, Lemma [lem-modes-of-cvg] ensures h_n  g almost surely as well.

  We next see that the metric projection of an ordered simple function onto G( {R}) remains ordered simple.

## Statement
  Let h= _{i=1}^{n}  _i 1_{A_i}  L^2_{ +} ( ) be an ordered simple function with  {A_1, ,A_n } an ordered partition of  {R}. Then  {proj}_{ G( {R})} h is also an ordered simple function on  {A_1,  , A_n }.

## Proof
  Suppose that  {proj}_{ G( {R})} h is not constant on A_j for some j=1, ,n. Define

   
    =
   {cases}
   {proj}_{ G( {R})} h &  {on } A_j^{ {c}},    
  c &  {on } A_j,
   {cases}
   

  where c= {proj}_{ G( {R})} h ( _*) and  _*= {argmin}_{   A_j}  h( ) - {proj}_{ G( {R})} h( ) . Then    G( {R}) and

   
     (h- {proj}_{ G( {R})} h)^2 , {d}       (h- )^2 , {d} ,
   

  a contradiction.

  A consequence of Proposition [prop-proj] is that metric projection onto G( {R}) preserves ordering.

## Statement
  Let g_1,g_2  L^2_{ +} ( ). If g_1  g_2, then

   
   {proj}_{ G( {R})} g_1    {proj}_{ G( {R})} g_2.
   

## Proof
  We first show that the statement holds for ordered simple functions. Let h_1= _{i=1}^{n} a_i 1_{A_i} and h_2= _{j=1}^{m} b_j 1_{B_j} where (A_1,  , A_n) and (B_1,  , B_m) are ordered partitions. Suppose h_1  h_2 but that  {proj}_{ G( {R})} h_1  greater   {proj}_{ G( {R})} h_2 on E=A_i  B_j for some i and j. Define

   
    &=( {proj}_{ G( {R})} h_1)  1_{E^{ {c}} }+( {proj}_{ G( {R})} h_2)  1_E ,  
   &=( {proj}_{ G( {R})} h_2)  1_{E^{ {c}} }+( {proj}_{ G( {R})} h_1)  1_E .
   

  Both   and   are clearly nonincreasing and thus  {R}-measurable. There are six possibilities for the values of these functions on E:  2

   h_2  h_1   {proj}_{ G( {R})} h_1   {proj}_{ G( {R})} h_2 ,
   h_2   {proj}_{ G( {R})} h_1  h_1   {proj}_{ G( {R})} h_2 ,
   h_2   {proj}_{ G( {R})} h_1   {proj}_{ G( {R})} h_2  h_1 ,
    {proj}_{ G( {R})} h_1  h_2  h_1   {proj}_{ G( {R})} h_2 ,
    {proj}_{ G( {R})} h_1  h_2   {proj}_{ G( {R})} h_2  h_1 ,
    {proj}_{ G( {R})} h_1   {proj}_{ G( {R})} h_2  h_2  h_1 .

    For Cases [case-1], [case-2], and [case-3],

   
     -h_2        {proj}_{ G( {R})} h_2-h_2   ;
   

  for Cases [case-5] and [case-6],

   
     -h_1        {proj}_{ G( {R})} h_1-h_1  ;
   

  and for Case [case-4], either of the following

   
     -h_2        {proj}_{ G( {R})} h_2-h_2  ,  
     -h_1        {proj}_{ G( {R})} h_1-h_1  
   

  must hold; all leading to contradictions.

  For the general case with g_1,g_2  L^2_{ +} ( ), we set g_0  g_2-g_1  L^2_{ +} ( ). By Corollary [cor-2.7], we have two sequences of nonnegative ordered simple functions (h_{0,n}) and (h_{1,n}) such that h_{0,n}  g_0 and h_{1,n}  g_1 in L^2-norm. Set h_{2,n}  h_{0,n}+h_{1,n}, which is nonnegative, ordered simple, and satisfies h_{2,n}  g_2 in L^2-norm and h_{2,n}  h_{1,n} for each n. By the continuity of the metric projection operator  {proj}_{ G( {R})},

   
   {proj}_{ G( {R})} g_1 =  _{n  }  {proj}_{ G( {R})} h_{1,n}    _{n  }  {proj}_{ G( {R})} h_{2,n} =  {proj}_{ G( {R})} g_2,
   

  as required.

  A slight refinement of the last step of the proof above yields the following.

## Statement
  Let g  L^2_{ +} ( ). If (h_n) is a monotone increasing sequence in L^2_{ +} ( ) converging to g, then ( {proj}_{ G( {R})} h_n) is a monotone increasing sequence in L^2_{ +} ( ) converging to  {proj}_{ G( {R})} g. Convergence is both in the sense of L^2-norm and almost surely.

## Proof
  Let h_n be a sequence of ordered simple function such that h_n  g almost surely and in L^2-norm. Continuity of  {proj}_{ G( {R})} yields

   
   {proj}_{ G( {R})} h_n   {proj}_{ G( {R})} g
   

  in L^2-norm. By passing to a subsequence if necessary, we may assume that this convergence also holds in the almost sure sense.

## Statement
  Let A   {R}. Then

   
   {proj}_{ G( {R})} (g 1_A) =  {proj}_{ G( {R})} (g 1_A)    1_A
    ( {proj}_{ G( {R})} g)   1_A.
   

## Proof
  We have

   
    (g 1_A-& {proj}_{ G( {R})} (g 1_A))^2 , {d}   
  &=  _A (g 1_A- {proj}_{ G( {R})} (g 1_A))^2 , {d}  +  _{A^{ {c}} } (g 1_A- {proj}_{ G( {R})} (g 1_A))^2 , {d}   
  &=  _A (g 1_A- {proj}_{ G( {R})} (g 1_A))^2 , {d}   +  _{A^{ {c}} } ( {proj}_{ G( {R})} (g 1_A))^2 , {d}   
  &    _A (g 1_A- {proj}_{ G( {R})} (g 1_A))^2 , {d}   
  &=   (g 1_A- {proj}_{ G( {R})} (g 1_A)  1_A)^2 , {d} .
   

  Since the projection is unique, we have  {proj}_{ G( {R})} (g 1_A) =  {proj}_{ G( {R})} (g 1_A)    1_A. As g 1_A  g, the monotonicity in Proposition [prop-proj-monotone] yields

   
   {proj}_{ G( {R})} (g 1_A) =  {proj}_{ G( {R})} (g 1_A)   1_A   ( {proj}_{ G( {R})} g)  1_A.  
   

  Let  {C}    {B} be a  -subalgebra. The Radon–Nikodym theorem states that for  -finite measures   and   on the measurable space ( {R}, {B}) with    , there exists a  {C}-measurable function  _ {C} such that  (A)= _A  _ {C}  , {d}  for any A  {C}.

  What happens if  {C} is not a  -subalgebra? For us, the most important case to consider is when  {C}= {R}, which is not a  -subalgebra. We will show in Corollary [cor-RNP] that  {R} satisfies a kind of Radon–Nikodym property: There is a  {R}-measurable function  _ {R} and a subcollection  {E}   {R} such that  (A)= _A  _ {R} , {d}  for any A   {E}. The bulk of the work is in establishing the following technical result.

## Statement
  Let g  L^2_{ +} ( ). Define the  -system  {E}(g)    {R} by

   
   {E}(g)     {  { {proj}_{ G( {R})} g greater r  } : r  0   }   { {R}  }.  {eq-E-g}
   

  Then for any E   {E}(g),

   
   _E   {proj}_{ G( {R})} g , {d}  =  _E  g , {d} .  {eq-3}
   

## Proof
  We establish the result in four steps, showing that

  it holds when g is an ordered simple function h;
  it holds for E= { {proj}_{ G( {R})} g greater r } under the assumption that  ( { {proj}_{ G( {R})} g= r }) = 0;
  it extends to all E= { {proj}_{ G( {R})} g greater r };
  it holds for E= {R}.

  Step [it-sim]: First we assume that we have an ordered simple function

   
  h= _{i=1}^{n}  _i 1_{A_i},   {proj}_{ G( {R})} h= _{i=1}^{n}  _i 1_{A_i}.
   

  So E= { {proj}_{ G( {R})} h greater r } can be written as E=A_1       A_k   {E}(h) where  _k greater r and  _{k+1}  r. Write  =( _1,  ,  _n),   =( _1,  ,  _n),  =( _1,  ,  _n) where  _i= (A_i), and let W= {diag}( ). Then   is the solution to the following quadratic programming problem:

   
   {minimize} &  (  - )^{  {T}} W ( - )   
   {subject~to} &   _1      _n  0.
   

  Observe that for

   
    =
   {bmatrix}
  1    &     -1    &        &          
  &   1      &   -1    &         
  &         &   {s}     & -1        
  &     &  &      1
   {bmatrix}, 
   ^{-1} =
   {bmatrix}
  1    &     1    &         &   1       
  &   1      &        &   1      
  &         &   {s}     &          
  &     &     &      1
   {bmatrix}.
   

  Let  =  . Then the quadratic programming problem above is equivalent to

   
   {minimize} &   ^{  {T}}  ^{-{  {T}}}W ^{-1}   - 2  ^{  {T}}  ^{-1} W     
   {subject~to} &  -    0.
   

  Standard KKT conditions yield

   
    = 2  ^{-{  {T}}}W( ^{-1}  - )=2  ^{-{  {T}}}W( - )
   

  or

   
   _1        
   _2       
      
   _n

  =2

  1    &         &        &          
  1    &   1      &       &         
       &          &   {s}     &         
  1   &  1   &   &      1

   _1    &         &        &          
  &    _2      &       &         
  &         &   {s}     &         
  &     &  &       _n

   _1- _1        
   _2- _2      
      
   _n- _n
  .  {eq-4}
   

  Since  _k = ( ^{-1}  )_k =  _k+ _{k+1}+ + _n greater r and  _{k+1}= _{k+1}+ _{k+2}+ + _n  r, we must have  _k greater 0. By the KKT complementary slackness condition,

   
   _k=2(  ^{-{  {T}}}W( - ))_k=2 _{i=1}^k  _i( _i- _i) =0.  {eq-lk}
   

  Hence we have

   
     ( {proj}_{ G( {R})} h)  1_E  , {d}  =  _{i=1}^k _i  _i =  _{i=1}^k _i  _i =    h  1_E  , {d} .
   

  Step [it-ass]: Next we drop the ordered simple assumption and just require that g  L^2_{ +} ( ) be a general function with

   
   ( { {proj}_{ G( {R})} g = r }) = 0.  {eq-FR0}
   

  Let (h_n) be a sequence of nonnegative ordered simple functions with h_n  g almost surely and in L^2-norm. So  {proj}_{ G( {R})} h_n   {proj}_{ G( {R})} g in L^2-norm and thus in measure. By passing through a subsequence if necessary, we may assume that  {proj}_{ G( {R})} h_n   {proj}_{ G( {R})} g almost surely and in L^2-norm. Set E= { {proj}_{ G( {R})} g greater r } and E_n= { {proj}_{ G( {R})} h_n greater r }, bearing in mind that we assume  :FR0. Then

   
     1_E - 1_{E_n}   ^2 &=   ( 1_E - 1_{E_n})^2 , {d}    
  &= (E)+ (E_n)-2 (E  E_n) =  (E  E_n) =
   (E  E_n^{ {c}} ) +  (E_n  E^{ {c}} ).
   

  Consider the null set N= { {proj}_{ G( {R})} h_n    {proj}_{ G( {R})} g }. If

   
  x  E  E_n^{ {c}} = { {proj}_{ G( {R})} g greater r }  { {proj}_{ G( {R})} h_n  r }
   

  infinitely often, then

   
   _{n  }  {proj}_{ G( {R})} h_n(x)  r  less   {proj}_{ G( {R})} g(x),
   

  and so x  N. Consequently,  _{n  } E  E_n^{ {c}}   N. On the other hand, we may decompose

   
  E_n  E^{ {c}} &= [ { { {proj}_{ G( {R})} h_n greater r }   { {proj}_{ G( {R})} g less r }} ]    [ { {proj}_{ G( {R})} h_n greater r }   { {proj}_{ G( {R})} g = r } ]   
  &  F_n   G_n.
   

  Since G_n is a null set for each n, if x  F_n infinitely often, then

   
   _{n  }  {proj}_{ G( {R})} h_n(x)  r  greater   {proj}_{ G( {R})} g(x),
   

  and so x  N as well. Consequently,  _{n  } F_n   N. We obtain

   
   _{n  }    1_E - 1_{E_n}   ^2 &    _{n  }  [  (E  E_n^{ {c}} ) +  (F_n) +  (G_n) ]   
  &    _{n  }  (E  E_n^{ {c}} ) +  _{n  }  (F_n)  
  &     ( _{n  } E  E_n^{ {c}}  ) +   ( _{n  } F_n ) = 0,
   

  and by H "older,

   
    h 1_E-h_n 1_{E_n} _1 &=   h 1_E - h 1_{E_n} + h 1_{E_n}-h_n 1_{E_n} _1   
  &    h ( 1_E -  1_{E_n}) _1  +   (h-h_n)  1_{E_n} _1    
  &    h      1_E -  1_{E_n}  +   h-h_n     1_{E_n}    0.
   

  The same argument also yields

   
  ( {proj}_{ G( {R})} h_n)  1_{E_n}  ( {proj}_{ G( {R})} g)   1_E
   

  in L^1-norm. By Lemma [lem-lp-imply-exch], we get

   
     g  1_E  , {d}  =  _{n  }    h_n  1_{E_n}  , {d} 
  = _{n  }    ( {proj}_{ G( {R})} h_n)   1_{E_n}  , {d} 
  =   ( {proj}_{ G( {R})} g)  1_E , {d} 
   

  as required.

  Step [it-ext]: We next omit the condition  :FR0. Let x=   { {proj}_{ G( {R})} g = r } and assume x greater -  for nontriviality. For any y less x, we have  {proj}_{ G( {R})} g(y)  r and so

   
   _{y  (- ,x)} {proj}_{ G( {R})} g(y)  r.  {eq-gyr}
   

  If we have strict inequality in  :gyr, then there exists   greater 0 such that  _{y  (- ,x)} {proj}_{ G( {R})} g(y)  greater  r+ . Thus

   
  E_r   { {proj}_{ G( {R})} g greater r }= { {proj}_{ G( {R})} g greater r+  }  E_{r+ }.
   

  Since  {proj}_{ G( {R})} g  r+  almost surely,  ( { {proj}_{ G( {R} )} g=r+  })=0, and

   
   _{E_r}  {proj}_{ G( {R})} g , {d}  =  _{E_{r+ }}  {proj}_{ G( {R})} g , {d} 
  = _{E_{r+ }} g , {d}  =  _{E_r}  g  , {d} .
   

  If we have equality in  :gyr, then for any k  {N}, we may pick x_k  (- ,x) such that

   
  r less  {proj}_{ G( {R})} g(x_k) less r+ {1}{k}
   

  and r_k  (r, {proj}_{ G( {R})} g(x_k)] such that

   
  r less r_k less r+ 1k   {and}   ( {proj}_{ G( {R})} g=r_k)=0.
   

  Hence E_k    { {proj}_{ G( {R})} g greater r_k }, k    {N}, is an increasing sequence of nested sets with E_k  E_r and so  _{k=1}^  E_k  E_r. Conversely, if y  E_r, i.e.,  {proj}_{ G( {R})} g(y) greater r, then there exists r_k such that r_k less  {proj}_{ G( {R})} g(y); so y  E_k; and so E_k  E_r. Define the finite measures

   
   (A)   _A  {proj}_{ G( {R})} g , {d}  ,   (A)   _A g , {d} 
   

  for any A  {B}. By the continuity of measure from below,

   
   (E_r) =  _{k  }  (E_k) =  _{k  }  (E_k) =  (E_r)
   

  as required.

  Step [it-R]: It remains to treat the case E =  {R}. We will show that    {proj}_{ G( {R})} g , {d}  =   g , {d}  by first establishing it for an ordered simple function h= _{i=1}^{n} _i 1_{A_i}. We may assume that  _k greater 0 and  _{k+1}= _{k+2}= = _n=0 without loss of generality. By  :4 and Step [it-sim],

   
   _n &= 2  _{i=1}^{n}  _i( _i- _i) = 2  _{i=1}^{k}  _i( _i- _i) + 2 _{j=k+1}^n  _i ( _i- _i)   
  &=	- _k -2 ( _{k+1} _{k+1}+ _{k+2} _{k+2}+ + _n _n).
   

  By  :lk,  _k = 0. By KKT dual feasibility,  _n  0. Since we also have  _i, _i  0, i=k+1, k+2, ,n,

   
   _n=-2 ( _{k+1} _{k+1}+ _{k+2} _{k+2}+ + _n _n)=0.
   

  It follows from  :4 that 0= _n=2 _{i=1}^{n}  _i( _i- _i) and so

   
      {proj}_{ G( {R})} h , {d}  =  _{i=1}^{n}  _iw_i= _{i=1}^{n}  _iw_i =    h , {d} .
   

  For a general function g  L^2_{ +} ( ), pick a sequence of nonnegative ordered simple functions h_n  g in L^2-norm and apply Lemma [lem-modes-of-cvg] to get

   
     g  , {d}  =  _{n  }    h_n  , {d} 
  = _{n  }     {proj}_{ G( {R})} h_n  , {d} =    {proj}_{ G( {R})} g  , {d} .  
   

  We state an immediate corollary of Theorem [thm-key-lemma].

## Statement
  Let g  L^2_{ +} ( ). If  {proj}_{ G( {R})} g (E)    {B}, then

   
   _E   {proj}_{ G( {R})} g , {d}  =  _E  g  , {d} .
   

## Proof
  Theorem [thm-key-lemma] says that  :3 holds for any E  {E}(g). The left and right sides of  :3 define finite measures   and   respectively, and  ( {R})= ( {R}) as in Step [it-ext] of the proof of Theorem [thm-key-lemma]. Since  {E}(g) is a  -system,  ( {E}(g))=( {proj}_{ G( {R})} g)^{-1}( {B}) by Lemmas [lem-pi-sys] and [lem-sigma-preimage]. Hence  :3 holds for all E  ( {proj}_{ G( {R})} g)^{-1}( {B}).

  We now arrive at the Radon–Nikodym property for  {R} mentioned earlier.

## Statement
  Let  ,  be Borel probability measures on ( {R}, {B}). Then the  {R}-measurable function

   
   _ {R}= {proj}_{ G( {R})}  { {d} }{ {d} },
   

  and the  -system  {E}( {d} / {d} )=  { { _ {R}  greater r }: r  0   }   { {R}  }    {R} satisfy

   
   (E)= _E  _ {R} , {d} 
   

  for any E   {E}( {d} / {d} ).

## Proof
  For any E   {E}( {d} / {d} ), it follows from Theorem [thm-key-lemma] that

   
   (E) =  _E  { {d} }{ {d} } , {d} 
  =  _E  {proj}_{ G( {R})}  { {d} }{ {d} } , {d} 
  =  _E  _ {R} , {d} . 
   

  We will show that the following definition of f-divergence over  {R} provides an affirmative answer to Question [ques-1]: Theorem [thm-main-theorem] shows that (a) when f is chosen to be f(t) =   t - 1  /2, we recover the Kolmogorov–Smirnov distance in  :KS; and Definition [def-Rfdiv] shows that by replacing  {R} by  {B}, we recover the standard f-divergence in  :f. A reminder of our convention in Section [sec-meas]: we assume that      whenever we write  {d}   /  {d}  . This is not an additional imposition; it is also a requirement for standard f-divergence in Definition [def-f].

## Statement
  Let   and   be Borel probability measures and  {R} be the class of rays. Then the f-divergence over  {R} is defined as

   
   {D}_f^ {R} (     )      f ( {proj}_{ G( {R})}  { {d} }{ {d} } ) , {d} .  {eq-Rfdiv}
   

  Henceforth we will use this terminology in conjunction with standard nomenclatures. For example when we speak of total variation or Hellinger distance over  {R} we mean the f-divergence over  {R} with f(t) =   t - 1  /2 or f(t) = ( {t} - 1)^2 respectively. Obviously, if we replace  {R} in  :Rfdiv by the Borel  -algebra  {B}, then  {D}_f^ {B} (     ) =  {D}_f(     ) and we recover the standard f-divergence in Definition [def-f]. So we may view the standard definition as "f-divergence over  {B}."

  We will provide abundant evidence in Section [sec-ineq] that our f-divergence over  {R} in Definition [def-Rfdiv] retains almost all known properties of the standard f-divergence. But our most rudimentary justification is Theorem [thm-main-theorem], i.e., the total variation distance on  {R} is exactly the Kolmogorov–Smirnov distance. To get there we need two corollaries.

## Statement
  Let g  L^2_{ +} ( ). Then for any A  {R},

   
   _A  {proj}_{ G( {R})} g  , {d}    _A g  , {d} .
   

## Proof
  By Proposition [prop-proj-indicator-ineq] and Theorem [thm-key-lemma], we have

   
   _A  {proj}_{ G( {R})} g  , {d}  =    ( {proj}_{ G( {R})} g)   1_A  , {d}         {proj}_{ G( {R})} (g  1_A)  , {d}  = _A g  , {d} .  
   

  The  -system  {E}(g) as defined in  :E(g) has the following property.

## Statement
  Let g  L^2_{ +} ( ). Then for any E  {E}(g),

   
  ( {proj}_{ G( {R})} g)   1_E =  {proj}_{ G( {R})} (g 1_E).
   

## Proof
  By Theorem [thm-key-lemma],

   
    ( {proj}_{ G( {R})} g)  1_E  , {d}  =   g 1_E  , {d}  =    {proj}_{ G( {R})} (g 1_E)  , {d} .
   

  Since ( {proj}_{ G( {R})} g)  1_E    {proj}_{ G( {R})} (g 1_E), we must in fact have equality.

  We now arrive at the main result of this section. The key to Theorem [thm-main-theorem] is Theorem [thm-key-lemma]. If we have an analogue of Theorem [thm-key-lemma] for a class of sets  {C}, then we have an "f-divergence on  {C}" for which an analogue of Theorem [thm-main-theorem] with  {C} in place of  {R} holds.

## Statement
  Let  ,  be Borel probability measures on ( {R}, {B}). Then

   
     {1}{2}     {proj}_{ G( {R})}  { {d} }{ {d} }-1    , {d}  =  _{A   {R}}  ,  (  (A)- (A)  ).  {eq-ks}
   

## Proof
  Let E= { {proj}_{ G( {R})}  {d} / {d}   greater  1 }. By Theorem [thm-key-lemma] and Corollary [cor-RNP],

   
   _A  {proj}_{ G( {R})}  { {d} }{ {d} } , {d}  =  _A  { {d} }{ {d} }  , {d}  =  (A)
   

  for any A   {E}( {d}  /  {d} ). So

   
     {1}{2}     {proj}_{ G( {R})}  { {d} }{ {d} }-1    , {d}  &=
   {1}{2} _E  {proj}_{ G( {R})}  { {d} }{ {d} }-1  , {d}  +  {1}{2} _{E^{ {c}} }  1-  {proj}_{ G( {R})}  { {d} }{ {d} }  , {d}   	  
  &= {1}{2} [2 _E  {proj}_{ G( {R})}  { {d} }{ {d} } , {d}  - 1 ] -  {1}{2} [ 2 _E  , {d}  -1 ]     
  &= _E  {proj}_{ G( {R})}  { {d} }{ {d} } , {d}  -  (E)    
  &= (E)- (E)    _{A   {R}} ,  ( (A)- (A) ),  
   

  noting that E= { {proj}_{ G( {R})}  {d}  /  {d}   greater  1 }   {R} as  {proj}_{ G( {R})} {d}  /  {d}    G( {R}). For the reverse inequality, by Corollary [cor-integral-proj-ineq], we have

   
   _A  (  {proj}_{ G( {R})}  { {d} }{ {d} } - 1  )  {d}     (A)- (A),
   

  for any A  {R}. By  :same,

   
      {1}{2}      {proj}_{ G( {R})}  { {d} }{ {d} }-1    , {d}  &=	 _E  (  {proj}_{ G( {R})}  { {d} }{ {d} }-1  )  {d}    
  &= _{A  {R}} (  _A  {proj}_{ G( {R})}  { {d} }{ {d} } , {d}  - (A) )    _{A  {R}}  ,  ( (A)- (A) )
   

  as required.

## Properties of the f-divergences over rays

Theorem [thm-main-theorem] serves as an indication that our notion of f-divergence over rays in Definition [def-Rfdiv] is the right one because it restricts to the Kolmogorov–Smirnov distance for a special choice of f. In this section, we will see that just about every property that we know holds for f-divergences also holds for f-divergences over  {R}. Henceforth we will denote the convex cone of functions convex on [0,  ) and both vanishing and strictly convex at 1 by

The strict convexity at 1 is as in [@Polyanskiy_Wu_2024]: For all x,y  [0, ) and t   (0,1) such that t x+(1- t)y=1, we have t f(x)+(1- t)f(y) greater 0. This condition guarantees that  {D}_f(   )=0 if and only if  = . As a precaution, in situations like the Kullback–Leibler divergence where f(x) = x   x, the value f(0) may only be defined in a limiting sense.

Again  ,  will denote Borel probability measures on ( {R}, {B}) throughout this section, with the implicit assumption that      whenever we speak of their Radon–Nikodym derivative  {d}  /  {d} .

## Statement
  Let f, g    {F}. Then the f-divergence over  {R} has the following properties:

  Linearity:  {D}_{  f +   g}^ {R} (     ) =    {D}_f^ {R}(     ) +    {D}_g^ {R}(     ) for any  ,    0.
  Nonnegativity:  {D}_f^ {R}(     )   0.
  Affine invariance: If g(x)=f(x)+c(x-1), c    {R}, then  {D}_f^ {R}(     ) =  {D}_g^ {R}(     ).
  Boundedness:  {D}_f^ {R}(     )   {D}_f(     ).
  Identity: If  {D}_f^ {R}(     ) =0 =  {D}_f^ {R}(     ), then  = .

## Proof
  Item [it-lin] is routine from definition. For item [it-pos], since f is convex, applying Jensen's inequality and Theorem [thm-key-lemma] gives

   
     f ( {proj}_{ G( {R})}  { {d} }{ {d} } ) , {d}    f (    {proj}_{ G( {R})}  { {d} }{ {d} } , {d}   )	=f (     { {d} }{ {d} } , {d}   ) =f(1)=0.
   

  Item [it-aff] follows from

   
   {D}_g^ {R} (     ) &=    f ( {proj}_{ G( {R})} { {d} }{ {d} } ) + c ( {proj}_{ G( {R})}  { {d} }{ {d} } - 1 )  , {d}    
  &=   f ( {proj}_{ G( {R})} { {d} }{ {d} } )  , {d}  + c    (  {proj}_{ G( {R})}  { {d} }{ {d} } -1  )  {d}  = {D}_f^ {R}(     ),
   

  noting that the last integral vanishes. The proofs for items [it-bd] and [it-id] are considerably more involved and will be deferred to Proposition [prop-cvxineq] and Corollary [cor-lowerbound] respectively.

  We caution the reader that special properties of a specific f-divergence may sometimes be lost for its counterpart over  {R}. For example, it is well-known that while f-divergence is generally not symmetric, i.e.,  {D}_f(     )    {D}_f(     ), the total variation distance is. This symmetry is lost for the total variation distance over  {R} as

  

  although one may recover it by symmetrizing:

  

  Strictly speaking, it is this symmetrized version  [t]{ { {D}}}_{ {  TV}}^ {R} that should be called the Kolmogorov–Smirnov  less i greater distance less /i greater  [@kelbert2023] although we have been loosely using the term for the  less i greater divergence less /i greater   {D}_{ {  TV}}^ {R} as well.

  This is also the reason why we need both  {D}_f^ {R}(     ) =0 and  {D}_f^ {R}(     ) = 0 in Theorem [thm-prop][it-id]. It would not be true otherwise. We illustrate this in Figure [#fig-three_images] with the total variation and Hellinger distances over  {R}. One can see that  {D}_f^ {R}(     ) = 0 or  {D}_f^ {R}(     ) = 0 does not necessarily imply   =   but that  {D}_f^ {R}(     ) =  {D}_f^ {R}(     ) = 0 does.

@figure #fig-three_images 40 Level curves of total variation D_  TV, total variation over rays D_  TV^ {R}, Hellinger distance D_  H and Hellinger distance over rays D_  H^ {R} for fixed  =[0.2,0.5,0.3] as   ranges over the simplex of distributions on a three-element set.
  figures/fig-three_images.png | width=100% | caption=bottom
Evidently, the projection operator  {proj}_{ G( {R})} plays a key role in our definition of f-divergence over  {R}. The next two results show how it interacts with nondecreasing functions and with convex functions.

## Statement
  Let f :  {R}    {R} be nondecreasing. If g  L^2_{ +} ( ) is almost surely continuous, then

   
     ( {proj}_{ G( {R})} g)   (f   {proj}_{ G( {R})} g)  , {d}  =     g   (f   {proj}_{ G( {R})} g) , {d} .
   

## Proof
  Let h= _{i=1}^{n}  _i 1_{A_i} and  {proj}_{ G( {R})} h =  _{i=1}^{n}  _i  1_{A_i}. Suppose  {proj}_{ G( {R})} h takes m distinct values  _1  greater     greater   _m where m   n. For each k=1, ,m, set

   
  E_k    _{i=1}^k { {proj}_{ G( {R})} h =  _i }   {E}(h).
   

  Let  _m   f( _m ) and  _{m-j}   f( _{m-j}) -  _{m-j+1}- _{m-j+2}-  - _m , j=1,  ,m-1. Then

   
     ( {proj}_{ G( {R})} h)   (f   {proj}_{ G( {R})} h)  , {d} 
  &=    ( {proj}_{ G( {R})} h)    ( _{i=1}^{n} f( _i) 1_{A_i} )  , {d}    
  &=    ( {proj}_{ G( {R})} h)    _{i=1}^{m}  _i  1_{E_i}  , {d}     
  &= _{i=1}^{m}  _i  _{E_i}  {proj}_{ G( {R})} h  , {d}  =	 _{i=1}^{m}  _i  _{E_i}  h  , {d}    
  &=   h    _{i=1}^{m}  _i  1_{E_i}  , {d}  =   h   (f   {proj}_{ G( {R})} h) , {d} .
   

  Now let h_n be a nondecreasing sequence of nonnegative ordered simple function that converges to g almost surely and in L^2-norm. By passing through a subsequence if necessary,  {proj}_{ G( {R})} h_n is a nonincreasing sequence that converges to  {proj}_{ G( {R})} g almost surely. Since f is nondecreasing,

   
  f   {proj}_{ G( {R})} h_n  f   {proj}_{ G( {R})} g
   

  almost surely. By the monotone convergence theorem,  *   (proj_ G( {R}) g)   (f  proj_ G( {R}) g) d  = _n     (proj_ G( {R}) h_n)   (f  proj_ G( {R}) h_n) d   = _n     h_n   (f  proj_ G( {R}) h_n) d  =   g   (f  proj_ G( {R}) g) d .    *

## Statement
  Let f :  {R}    {R} be convex. If g  L^2_{ +} ( ) is almost surely continuous, then

   
     f   {  {proj}_{ G( {R})} g}  , {d}       f  g  , {d} .
   

## Proof
  By convexity,

   
  f ( {proj}_{ G( {R})} g(x)  )-f (g(x) )  f' ( {proj}_{ G( {R})} g(x)  )   ( {proj}_{ G( {R})} g(x)-g(x) )
   

  almost surely. Integrating with respect to   and applying Lemma [lem-integral-proj-eq] to f', we get

   
    f   {  {proj}_{ G( {R})} g} - f  g , {d}      f'( {proj}_{ G( {R})} g)  ( {proj}_{ G( {R})} g- g) , {d}  =0.  
   

  Theorem [thm-prop][it-bd] follows from Proposition [prop-cvxineq] since any f    {F} is convex and so

  

  It remains to establish Theorem [thm-prop][it-id], whose proof will take four intermediate results: Propositions [prop-Rfdiv-in-fdiv] and [prop-fdiv-in-Rfdiv], Corollaries [cor-Rfdiv-iff-fdiv] and [cor-lowerbound], each of independent interest. We begin by showing how we may convert f-divergence over rays to standard f-divergence.

## Statement
  For any Borel probability measures   and  , there exists a Borel probability measure   such that for any f  {F},

   
   {D}_f^ {R}(     ) =  {D}_f(     ).
   

## Proof
  We define   by

   
   (B)    _B  {proj}_{ G( {R})} { {d} }{ {d} }  , {d} 
   

  for any B  {B}. By Corollary [cor-RNP],   is a probability measure absolutely continuous with respect to  . Hence

   
   { {d} }{ {d} }= {proj}_{ G( {R})}  { {d} }{ {d} }
   

  and so

   
   {D}_f^ {R}(     ) =    f ( {proj}_{ G( {R})} { {d} }{ {d} } ) , {d}  =    f ( { {d} }{ {d} } ) , {d}  = {D}_f(     ).  
   

  Next we do the reverse: converting standard f-divergence to f-divergence over rays.

## Statement
  For any Borel probability measures   and  , there exist Borel probability measures  ,   such that for any f  {F},

   
   {D}_f(     ) =  {D}_f^ {R}(     ).
   

## Proof
  The distribution function m : [0, )   [0,1] of  {d}  /  {d}  is given by

   
  m( )      (  { x     :  { {d} }{ {d} }(x)  greater      }  )
   

  for any     [0, ). Since m may not be injective, we define its generalized inverse   : [0,1]   [0, ),

   
    (u)      {     [0, ) : m( )  u }
   

  for any u [0,1]. Thus   may be viewed a decreasing rearrangement of  {d}  /  {d}  on [0,1] satisfying

   
     (  {x     :  { {d} }{ {d} }(x) greater     } ) =   ( {u  [0,1] : (u) greater   } ),
   

  with   the Lebesgue measure on [0,1] [@folland1999]. Let T: [0,1]    {R} be a strictly increasing measure-preserving transformation. Define the probability measures

   
   (A)    (T^{-1}(A)), 
   (A)    _{T^{-1}(A)}    , {d} 
   

  for any A    {B}. Since   is nonincreasing and T^{-1} is increasing, the Radon–Nikodym derivative

   
   { {d} }{ {d} } =    T^{-1}
   

  is also nonincreasing on  {R}, so  {d} / {d}  =  {proj}_{G( {R})}  {d} / {d} . Hence, for any f  {F},

   
   {D}_f(     ) =   f ( { {d} }{ {d} } ) , {d}  = _{[0,1]} f( ) , {d} 
  =   f(   T^{-1}) , {d}  =    f ( {proj}_{ G( {R})} { {d} }{ {d} } ) , {d}  =  {D}_f^{ {R}} (   )
   

  as required.

  : In this article, we use the  less i greater decumulative less /i greater  distribution function instead of the more common cumulative distribution function. They are equivalent — we could have used the latter but it introduces more notational clutter. Another advantage is consistency with our discussion of Choquet integrals in Section [sec-cho].

  Collectively, Propositions [prop-Rfdiv-in-fdiv] and [prop-fdiv-in-Rfdiv] lead to the following conclusion: An inequality relation between two divergences hold if and only if that same relation hold for their counterparts over rays.

## Statement
  Let f, g  {F} and  ,   : [0, )    {R}. Then

   
   ( {D}_f(     ))   ( {D}_g(     ))
   

  holds for all Borel probability measures   and   if and only if

   
   ( {D}^ {R}_f(     ))   ( {D}^ {R}_g(     ))
   

  holds for all Borel probability measures   and  .

## Proof
  Suppose  ( {D}_f(     ))   ( {D}_g(     )) for all   and  . By Proposition [prop-Rfdiv-in-fdiv], there exists   such that

   
   ( {D}_f^ {R}(     )) =  ( {D}_f(     ))   ( {D}_g(     ))= ( {D}_g^ {R}(     )).
   

  Conversely, suppose  ( {D}_f^ {R}(     ))   ( {D}^ {R}_g(     )) for all   and  . By Proposition [prop-fdiv-in-Rfdiv], there exist   and   such that

   
   ( {D}_f(     ))=  ( {D}_f^ {R}(     ))   ( {D}_g^ {R}(     )) =  ( {D}_g(     )). 
   

  As most readers familiar with f-divergences would suspect, the total variation distance plays a somewhat special role among all f-divergences. One striking property [@brocker2009] is that it serves as a kind of universal lower bound for all f-divergence, in the sense that

  

  where  {f}(x)   f(1+x) + f(1-x) is the symmetrized function of f. Note that  {D}_{ {  TV}}(     ) takes value in [0,1], so the f(1-x) term is always evaluated within the domain of f    {F}. A consequence of our definition of  {F} in  :mathcalF is that  {f} is increasing and  {f}(x) greater 0 when x greater 0. So by Corollary [cor-Rfdiv-iff-fdiv], the same result holds verbatim for divergences over rays.

## Statement
  Let f    {F} and set  {f}(x)   f(1+x) + f(1-x) for x   [0,1]. Then

   
   {f} ( {D}^ {R}_{ {  TV}}(     ) )    {D}^ {R}_f(     ).
   

  Theorem [thm-prop][it-id] now follows directly from Corollary [cor-lowerbound]: If  {D}^ {R}_f(     ) = 0, then  {f} ( {D}^ {R}_{ {  TV}}(     ) ) = 0. So  {D}^ {R}_{ {  TV}}(     ) = 0 as  {f} is strictly increasing and  {f}(0) = 0. Since we have also assumed that  {D}^ {R}_f(     ) = 0, we get  {D}^ {R}_{ {  TV}}(     ) = 0, and thus  [t]{ { {D}}}_{ {  TV}}^ {R}(     ) = 0. By  :dist, we deduce that   =   over  {R}. But  {R} is a  -system that generates  {B}. So Lemma [lem-pi-sys] assures that we have   =  .

  We end this section with another demonstration of the utility of Corollary [cor-Rfdiv-iff-fdiv]: It allows us to extend essentially all known relations between divergences to their counterparts over rays.

## Statement
  The following inequalities hold verbatim when each  {D}_f is replaced by  {D}_f^ {R}.

  Total variation and Hellinger:  *  12 D_  H^2(     )   D_  TV(     )   D_  H(     )  1-  [t]D_  H^2(     )4   1,  D_  TV(     )    -2   l(1-  [t]D_  H^2(     )2r).  *
  Kullback–Leibler and total variation:  * D_  TV^2(     )    12D_  KL(     ),   (  1+D_  TV(     )1-D_  TV(     ) r) - 2 D_  TV(     )1+D_  TV(     )   D_  KL(     ),  D_  KL(     )     l(1+ 12 _  D_  TV(     )^2r)    12 _  D_  TV(     )^2,  * where  _{ }     _x  (x). These are known respectively as Pinsker, strong Pinsker, and reverse Pinsker inequality.
  Total variation and  ^2:  * D_  TV^2(     )    14D_ ^2( ,  ),   D_  TV(     )        12,  _ ^2(     )1+D_ ^2( ,  )  ,  4 D_  TV^2(     )    (D_  TV(     ))   D_ ^2(     ),  * where   (t)=  {cases}4 t^2 & t   1/2,   t/(1-t) & t   1/2.  {cases}
  Kullback–Leibler and Hellinger:  * D_  H^2(     )  2    22-D_  H^2(     )   D_  KL(     ),  D_  KL(     )       (1/ _ -1 )1-2 _  (1 - ( 1-D_  H^2(     ))^2 ).  *
  Kullback–Leibler and  ^2:  {D}_{ {  KL}}(     )     (1+ {D}_{ ^2}(     ) )    {D}_{ ^2}(     ).
  Le Cam and Hellinger:  {1}{2}  {D}_{ {  H}}^2(     )    {D}_{ {  LC}}(     )    {D}_{ {  H}}^2(     ).
  Le Cam and Jensen–Shannon:  {D}_{ {  LC}}(     )    {D}_{ {  JS}}(     )   2   2  {D}_{ {  LC}}(     ).

## Proof
  These are well-known inequalities between the respective f-divergences: the two inequalities in [tvh] may be found in [@Polyanskiy_Wu_2024] and [@Gilardoni2010] respectively; the three inequalities in [kltv] in [@Tsybakov2009], [@Vajda1970], and [@Sason2016] respectively; those in [tvchi], [klh], and [klchi] may be found in [@Polyanskiy_Wu_2024]; [lch] in [@LeCam1986]; [lcjs] in [@Topsoe2000]. It follows from Corollary [cor-Rfdiv-iff-fdiv] that these relations also hold for the corresponding f-divergences over  {R}.

  Ultimately, a definition is justified by the richness of results that can be proved with it. We view the results in this section as evidence that the f-divergence over rays as defined in Definition [def-Rfdiv] is the "right" one. In this regard, the next section will supply another major piece of evidence.

## Glivenko–Cantelli theorem for f-divergences over rays

Put in our context, the original Glivenko–Cantelli theorem in Theorem [thm-GC] states that empirical distributions converge to the target distribution almost surely in total variation distance over  {R}, as defined in Definition [def-Rfdiv]. Here we generalize this result to all f-divergences over  {R}.

As in the case of total variation distance, this convergence does not always hold if we replace  {R} with  {B} or some other subsets of  {B}. Examples [ex-tv] and [ex-gc], where  _{n  }  {D}_{ {  TV}}( _n    ) greater 0, can be readily extended to any f  {F} by way of Corollary [cor-lowerbound]:

 
0 less  {f} ( _{n  }  {D}_{ {  TV}}( _n    ) ) =  _{n  }  {f} ( {D}_{ {  TV}}( _n    ) )    {D}_f( _n    ),
 

i.e., the f-divergence between the empirical distribution and the target does not in general converge to 0 almost surely. Our main result is that it holds for f-divergence over rays: For any f  {F}, Theorems [thm-GC1] and [thm-GC2] collectively show that almost surely

Note that an f-divergence is generally not symmetric in its arguments so we need to establish both equalities.

We will examine more carefully why a sequence of empirical measures can converge on  {R} but fails to converge on  {B}. It turns out that a necessary condition is that its corresponding sequence of Radon–Nikodym derivatives does not converge to 1, but the sequence of their projections onto G( {R}) does.

## Statement
  Let   be a Borel probability measure and  _n be the corresponding empirical measure, n    {N}. Suppose the Radon–Nikodym derivative  {d} _n /  {d}  exists for all n  {N} and are uniformly bounded. If

   
   _{A  {B}} ( _n(A)- (A) )   0   {and}   _{A  {R}} ( _n(A)- (A) )  0,
   

  then

   
   { {d} _n}{ {d} }   1   {and}   {proj}_{ G( {R})}   { {d} _n}{ {d} }   1,
   

  where convergence are all in an almost sure sense.

## Proof
  Suppose  _{n  }  {d} _n /  {d}  = 1. Then

   
  0 =     {1}{2}      _{n  }  { {d} _n}{ {d} } - 1    , {d} 
     _{n  }     {1}{2}     { {d} _n}{ {d} } - 1    , {d}  =  _{n  }  {D}_{ {  TV}}( _n    )   0.
   

  So  _{n  }  {D}_{ {  TV}}( _n    ) = 0, a contradiction, and thus  {d} _n/ {d}     1. By assumption,  {d} _n /  {d}   c for all n    {N} and for some constant c  greater  0. It then follows from Proposition [prop-proj-monotone] that

   
   {proj}_{ G( {R})}  { {d} _n}{ {d} }   {proj}_{ G( {R})} c =c
   

  for all n, i.e., the sequence ( {proj}_{ G( {R})}  {d} _n /  {d} )_n is also uniformly bounded. Since  _{ {  VC}}( {R}) less  , it follows from the Vapnik–Chervonenkis theorem (see p. [pg-VC] for a statement) that

   
   _{n  } {D}^ {R}_{ {  TV}}( _n    )= _{n  }  _{A  {R}} ,  ( _n(A)- (A) )=0
   

  almost surely; taken together with the bounded convergence theorem,

   
  0 &=  _{n  }  _{A  {R}} ,  ( _n(A)- (A) )=  _{n  }    {1}{2}     {proj}_{ G( {R})}  { {d} _n}{ {d} }-1   , {d}    
  &=   {1}{2}    _{n  } {proj}_{ G( {R})}  { {d} _n}{ {d} }-1   , {d}    0.
   

  Hence the last integrand must converge to zero, or, equivalently,

   
   _{n  } {proj}_{ G( {R})}  { {d} _n }{  {d} }  = 1.    {eq-RN1}
   

  With the observation in Proposition [prop-RN], we obtain the left half of  :main.

## Statement
  Let  {R} be the class of rays, f  {F} as in  :mathcalF,   a Borel probability measure, and  _n the corresponding empirical measure, n    {N}. Then almost surely

   
   _{n  }  {D}_f^ {R}( _n    )  = 0.
   

## Proof
  By  :RN1 and the reverse Fatou lemma,

   
  0 &=        f ( _{n  }  {proj}_{ G( {R})}  { {d} _n}{ {d} } )   , {d} =    _{n  }   f (  {proj}_{ G( {R})}  { {d} _n}{ {d} } )   , {d}    
  &   _{n  }       f (  {proj}_{ G( {R})}  { {d} _n}{ {d} } )   , {d}      _{n  }       f (  {proj}_{ G( {R})}  { {d} _n}{ {d} } ) , {d}     0.
   

  Hence

   
   _{n  }    f ( {proj}_{ G( {R})}  { {d} _n}{ {d} } ) , {d}  =  _{n  } D^ {R}_f( _n    )=0.  
   

  The following "reciprocal" of  :RN1 will lead us to the right half of  :main.

## Statement
  Let   be a Borel probability measure and  _n be the corresponding empirical measure, n    {N}. Suppose the Radon–Nikodym derivative  {d} _n /  {d}  exists for all n  {N} and are uniformly bounded. Then almost surely

   
   _{n  }  {proj}_{ G( {R})}  { {d} }{ {d} _n} = 1.
   

## Proof
  Let x_n     {proj}_{ G( {R})} ( {d}  /  {d} _n)-1  /2. Since  _{ {  VC}}( {R}) less  , it follows from the Vapnik–Chervonenkis theorem that

   
   _{A  {R}}  (  (A)- _n(A) ) =
   _{n  }    x_n  , {d} _n = 0.
   

  By assumption,  {d}  /  {d} _n less c for all n    {N} and for some constant c  greater  0. If  _{n  } x_n  0, then there exists   greater 0 and subsequences (x_{n_k}) and ( _{n_k}) such that

   
     less     x_{n_k} , {d}  =    x_{n_k} { {d} }{ {d} _{n_k}} , {d} _{n_k}   c    x_{n_k} , {d} _{n_k}  0,
   

  a contradiction, and thus  _{n  } x_n=0.

## Statement
  Let  {R} be the class of rays, f  {F} as in  :mathcalF,   a Borel probability measure, and  _n the corresponding empirical measure, n    {N}. Then almost surely

   
   _{n  }  {D}_f^ {R}(     _n)  = 0.
   

## Proof
  Let y_n     f( {proj}_{ G( {R})}  {d}  /  {d} _n) . Since f is continuous at 1,

   
   _{n  } y_n =    f ( _{n  }  {proj}_{ G( {R})}  { {d} }{ {d} _n} )  =0.
   

  So

   
        f ( {proj}_{ G( {R})}  { {d} }{ {d} _n} )  , {d} _n          f ( {proj}_{ G( {R})}  { {d} }{ {d} _n} )   , {d} _n  =  _n y_n.
   

  If  _n y_n    0, then there exists    greater  0 and a subsequence (y_{n_k}) such that

   
     less    _{n_k} y_{n_k}      y_{n_k}   0,
   

  a contradiction, and thus  _{n  }  _ny_n = 0, giving us the required result.

  The following is an immediate consequence of Theorems [thm-GC1] and [thm-GC2].

## Statement
  Let  {R} be the class of rays, f  {F} as in  :mathcalF,   a Borel probability measure, and  _n the corresponding empirical measure, n    {N}. Then almost surely

   
   _{n  }     { {D}_f^ {R}(     _n),  {D}_f^ {R}( _n    )  } = 0.
   

  One advantage afforded by the version in Corollary [cor-GC3] is that the expression

  

  defines a distance (and not just a divergence) between probability measures. For f(t) =   t - 1  /2, this is exactly the Kolmogorov–Smirnov distance in  :dist. We may of course also replace the expression with an L^p variant for any p   [1,  ).

## Vapnik–Chervonenkis theory for f-divergence

A natural follow-up question from the last section is: Given that we have a Glivenko–Cantelli theorem for f-divergence, is a Vapnik–Chervonenkis theory for f-divergence within reach? A first goal of such a theory would be to extend the work in this article from the class of rays  {R} to more general classes  {C}    {B}. Surprisingly, we found that the original Vapnik–Chervonenkis theorem [@VapnikChervonenkis1971] provides a key.

Replace  {R} by a class  {C}   {B} in the definition of G( {R}) in  :GR. As Section [sec-Rfdiv] shows, if G( {C}) satisfies the conclusions of Proposition [prop-FR] and Theorem [thm-main-theorem] with  {C} in place of  {R}, then Definition [def-Rfdiv] with  {C} in place of  {R} gives a well-defined f-divergence over  {C}. We formalize this with a definition.

## Statement
  We say that  {C}   {B} is a pre-Glivenko–Cantelli class if for any Borel probability measure  ,

   
  G( {C})    {g  L^2( ) :  { g greater r  }    {C}  { for all } r  {R}  }
   

  is a closed convex cone in L^2 ( ); and for any pair of Borel probability measures   and  ,

   
   _{A  {C}} ,  ( (A)- (A) )=    {1}{2}    {proj}_{ G( {C})} { {d} }{ {d} }-1   , {d} .
   

  We may speak freely of  {D}^ {C}_f  whenever we have a pre-Glivenko–Cantelli class  {C} and an f    {F}. We show that the first requirement in Definition [def-preGC] follows as long as  {C} is closed under union and intersection, noting that both  {R} and any  -subalgebra of  {B} will have this property.

## Statement
  If  {C}    {B} is closed under countable unions and intersections, then  G( {C}) is a closed convex cone in L^2( ).

## Proof
  The sum of two functions in  G( {C}) remains in it as

   
   {g_1+g_2  greater  c } =  _{q  {Q}}  {g_1 greater c-q }   {g_2 greater q }    {C}.
   

  From this it is routine to verify that  G( {C}) is a convex cone. If g_n  G( {C}) is a sequence with   g_n-g     0, then g_n  g in  -measure. By passing through a subsequence if necessary, we may assume that g_n   g almost surely. It then follows from the definition of pointwise convergence that

   
   {g greater c } =  _{k  1}  _{m  1} _{n  m}   {g_n greater c+ {1}{k}  }    {C}
   

  and so g   G( {C}). Hence  G( {C}) is closed.

  The second requirement in Definition [def-preGC] is usually harder to establish. For  {B} it is immediate but for  {R} it took nearly the whole of Section [sec-Rfdiv]. We will extend the former to include all  -subalgebras of  {B}.

## Statement
  Any  -subalgebra  {C}   {B} is a pre-Glivenko–Cantelli class.

## Proof
  If  {C} is a  -subalgebra, then the restrictions of Borel probability measures   and   to  {C},   _ {C} and   _ {C}, remain probability measures [@Schilling2017]. Let g be an almost surely nonnegative  {C}-measurable function, i.e.,  {g greater c }  {C} for all c  {R}. Then

   
   _A g , {d}  _ {C} =  _A g , {d} 
   

  for any A  {C}, i.e., the value of the integral is preserved. If    , then   _ {C}   _ {C}, ensuring that the Radon–Nikodym derivative  {d}  _ {C} /  {d}  _ {C} exists and that

   
   _A  { {d}  _ {C}}{ {d}  _ {C}}  , {d}  = _A  { {d}  _ {C}}{ {d}  _ {C}}  , {d}  _ {C} =   _ {C}(A) =  (A) = _A  { {d} }{ {d} }  , {d} 
   

  for any A  {C}. So  {d}  _ {C} /  {d}  _ {C} is indeed the conditional expectation and

   
   { {d}  _ {C}}{ {d}  _ {C}} =  {E}_{ } [ { {d} }{ {d} }   {C} ] = {proj}_{G( {C})} { {d} }{ {d} }  {eq-ceproj}
   

  by [@Bobrowski2005]. Hence

   
   {D}_{ {  TV}}^ {C}(     ) &=     {1}{2}     {proj}_{G( {C})} { {d} }{ {d} }-1   , {d}  =    {1}{2}    { {d}   _ {C}}{ {d}   _ {C}}-1   , {d}   
  & =    {1}{2}    { {d}   _ {C}}{ {d}   _ {C}}-1   , {d}  _ {C} = _{A  {C}} ,  ( (A)- (A) ).  
   

  So Definition [def-preGC] is not vacuous: The class of rays  {R} and any  -subalgebra of  {B} give two examples of pre-Glivenko–Cantelli classes. The reason for introducing this notion is that any finite vc-dimensional pre-Glivenko–Cantelli class gives us a Vapnik–Chervonenkis theorem for f-divergence.

## Statement
  Let f  {F} and  {C} be a pre-Glivenko–Cantelli class. If  _{ {  VC}}( {C})  less   , then almost surely

   
   _{n  } {D}_f^{ {C}}( _n    )=0
  = _{n  } {D}_f^{ {C}}(     _n).  {eq-postGC}
   

## Proof
  All that we really need to observe is that the whole of Section [sec-GC] does not depend on the fact that  {R} is the class of rays — every result therein holds verbatim with  {C} in place of  {R} as long as  {D}_f^ {C} is well-defined, i.e., as long as  {C} is a pre-Glivenko–Cantelli class. The original Vapnik–Chervonenkis theorem [@VapnikChervonenkis1971], as applied in Propositions [prop-RN] and [prop-RN2], shows that a pre-Glivenko–Cantelli class  {C} with finite vc-dimension must satisfy  :postGC almost surely.

  With Theorem [thm-postGC] we are led to the following definition in analogy with standard Glivenko–Cantelli class (i.e., with respect to total variation distance).

## Statement
  Let f    {F} and  {C}   {B} be a pre-Glivenko–Cantelli class for f. We say that  {C} is a Glivenko–Cantelli class for f if  :postGC holds almost surely.

  Note that we need to restrict ourselves to pre-Glivenko–Cantelli classes so that  {D}_f^{ {C}} is well-defined. It is nevertheless possible for such a Glivenko–Cantelli class to have infinite vc-dimension, so Theorem [thm-postGC] merely provides a sufficient criterion.

## Statement
  Let  {E}=(E_n)_{n  {N}} be a countable partition of  {R} with measurable E_n, n    {N}. Let  {C}= ( {E})  {B} be the  -algebra generated by  {E}. So any set in  {C} can be expressed as a countable union of sets in  {E} [@Cinlar2011]. Thus any  {C}-measurable function must be a simple function h= _{n=1}^{ }  _n 1_{E_n}. Any pair of Borel probability measures   and   restrict to probability measures   _ {C} and   _ {C} with Radon–Nikodym derivative

   
   { {d}  _ {C}}{ {d}  _ {C}}= _{n=1}^{ }  _n 1_{E_n}.
   

  For any m    {N},

   
    _ {C}(E_m) =  _{E_m}  { {d}   _ {C}}{ {d}   _ {C}}  , {d}  _ {C}	 =    1_{E_m}  _{n=1}^{ }  _n 1_{E_n}  , {d}  _ {C} = _m    _ {C}(E_m).
   

  By  :ceproj,

   
   {proj}_{G( {C})}  { {d} }{ {d} }
  = { {d}  _ {C}}{ {d}  _ {C}}= _{n=1}^{ } 1_{E_n}  {  _ {C}(E_n)}{  _ {C}(E_n)},
   

  and so the f-divergence over  {C} is given by

   
   {D}_f^ {C}( _n    ) =   {D}_f( _n _ {C}     _ {C})
  = _{i=1}^{ } f ( { _n _ {C}(E_i)}{  _ {C}(E_i)} )   _ {C}(E_i)	.
   

  If the sequence  ( _n _ {C}(E_k) /   _ {C}(E_k) )_{k    {N}} is uniformly bounded, then

   
   _{n  } {D}_f^ {C}( _n    ) &=  _{n  } _{i=1}^{ } f ( { _n _ {C}(E_i)}{  _ {C}(E_i)} )   _ {C}(E_i)  
  &   _{i=1}^{ }  _{n  } f ( { _n _ {C}(E_i)}{  _ {C}(E_i)} )   _ {C}(E_i) = _{i=1}^{ } f ( _{n  }  { _n _ {C}(E_i)}{  _ {C}(E_i)} )   _ {C}(E_i) =0.
   

  So  _{n  }  {D}_f^ {C}( _n    ) = 0 almost surely. Likewise  _{n  }  {D}_f^ {C}(     _n) = 0 almost surely. Hence  {C} satisfies  :postGC almost surely even though  _{ {  VC}}( {C}) =  .

## Choquet integral

To address Question [ques-1], our initial thought was to employ the Choquet integral [@choquet1953; @Denneberg1994], promising because it allows one to work with an arbitrary class  {C}   2^  with essentially no condition imposed (unlike  -system or  -algebra). This is perfect for us as it seems that we could have taken  {C} =  {R} but it did not work. We think it might be instructive to record the difficulties encountered as we remain optimistic that it is not a dead end.

The Lebesgue integral defines integration with respect to a measure; Choquet integral extends this to so-called "capacities." Let   be a set and  {C}  2^  be a collection of subsets with  ,   {C}. A function  : {C}  {R} is called a  less i greater capacity less /i greater  on  {C} if it satisfies

1. normalization:  ( )=0;
2. monotonicity:  (A)   (B) whenever A  B, A,B  {C}.

A function g:   {R} is  {C}-measurable if  {g greater t }    {C} for all t  {R}. Let B_{ +} ( {C}) be the set of all bounded, nonnegative,  {C}-measurable functions. The distribution of g  B_{ +} ( {C}) is the function m_{ , g} :  {R}   [0, ), t    ( { g greater t  }). The Choquet integral of the function g with respect to the capacity   is then

where the right-hand side is a Riemann integral. Choquet coincides with Lebesgue when   is a measure [@Denneberg1994].

For the class of rays  {R}, it is easy to see that  _ {R}, the restriction of   to  {R}, is a capacity. So we could simply define f-divergence over  {R} as

Two immediate problems are that the Radon–Nikodym derivative  {d} _ {R} /  {d} _ {R} cannot be easily defined and the function f( {d} _ {R} /  {d} _ {R}) may not be  {R}-measurable, i.e., nonincreasing. The first problem has been discussed extensively [@Graf1980; @Harding1997; @Narukawa2007; @Sugeno2013; @Torra2016] but all assumed that  {C} is a  -algebra and thus inapplicable to  {R}. One might think that a way around these problems is to extend the domain of  _ {R} and  _ {R} back to the whole of  {B}, i.e.,

 
0 &  {if } A    {B}    {R},
 

and likewise for   _ {R}. But now   _ {R} and   _ {R} fail monotonicity and are not even capacities.

We are slightly disappointed that the discussions in [@Graf1980; @Harding1997; @Narukawa2007; @Sugeno2013; @Torra2016] are all based on the assumption that  {C} is a  -algebra (if so, then why not just use standard Lebesgue integral?) but interested readers may have better luck where we and these authors failed:

## Statement
  Is it possible to define an f-divergence using Choquet integral for a reasonably general class  {C}    {B} so that Theorems [thm-prop] and [thm-rel] hold true?

  By "reasonably general" we expect  {C} to cover at least the requirements of Lemma [lem-moregen], or perhaps be a  -system or a  -system, certainly not just a  -algebra. A positive answer to this open problem should provide an alternative to Definition [def-Rfdiv] and could potentially be useful for developing the Vapnik–Chervonenkis theory for f-divergence in Section [sec-VC].

## Conclusion

As we have noted in Section [sec-intro], the total variation distance plays an outsize role in traditional theoretical statistics but modern AI applications often relies on f-divergences other than the total variation distance. The work in this article would hopefully shed light on how one may extend classical results in statistics to other f-divergences.

