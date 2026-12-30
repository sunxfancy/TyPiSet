@import figures
@import tables
@import listings
@article

# Universal distribution of the empirical coverage in split conformal prediction
@author Paulo C. Marques F.
@affiliation Insper Institute of Education and Research, Rua Quatá, 300, São Paulo, 04546-042, SP, Brazil
@abstract When split conformal prediction operates in batch mode with exchangeable data, we determine the exact distribution of the empirical coverage of prediction sets produced for a finite batch of future observables, as well as the exact distribution of its almost sure limit when the batch size goes to infinity. Both distributions are universal, being determined solely by the nominal miscoverage level and the calibration sample size, thereby establishing a criterion for choosing the minimum required calibration sample size in applications.
@keywords Prediction sets , Batch mode prediction , Empirical coverage , Split conformal prediction , Calibration sample size , de Finetti's representation theorem.

## Introduction

Conformal prediction is a framework developed to quantify the confidence in the forecasts made by general predictive models which is quickly moving the field of machine learning from a stage dominated by point predictions to a new period in which forecasts are summarized by prediction sets with statistical guarantees. Several features make conformal prediction appealing for use with contemporary machine learning algorithms: it is universal (distribution-free), able to handle high-dimensional data, model agnostic, and its properties hold for finite samples [@vovk1999; @vovk2005; @fontana]. Notably, the split conformal prediction algorithm [@papadopoulos; @lei] is a widely adopted conformalization technique which strikes a balance between predictive properties and computational cost. Our goal in this paper is to identify the exact distribution of the empirical coverage of prediction sets produced by the split conformal prediction procedure for a finite batch of future observables, as well as to determine the exact distribution of its almost sure limit when the batch size tends to infinity. Both distributions are universal in the sense that they are determined solely by the nominal miscoverage level and the calibration sample size. The distribution of the empirical coverage was investigated for the first time in [@vovk2013] and [@hulsman], with further discussion in [@angelopoulos]. Our contribution consists in a formulation that emphasizes the role of the data exchangeability assumption and the combinatorial nature of the aforementioned properties of the empirical coverage, which are derived using standard exchangeability tools. Although this investigation pertains to the foundations of conformal prediction, the results are eminently practical and lead to a criterion summarized in Table 1 for the choice of the calibration sample size in applications.

## Split conformal prediction

Let ( , F,P) denote the underlying probability space from which we induce the distributions of all random objects considered in the paper.

@definition Dfn
  A sequence of random objects  _i _i 1 is exchangeable if, for every n 1 and every permutation ~:~ 1, ,n   1, ,n , the random tuples (O_1, ,O_n) and (O_ (1), ,O_ (n)) have the same distribution.

  We are in a supervised learning setting [@esl] in which for each sample unit we have a d-dimensional vector of predictors X_i R^d and a response variable Y_i Y. Specifically, in regression tasks with univariate response we take Y= R and in classification problems Y= 1, ,L  is a set of class labels. We have a data sequence of random pairs laid out as

  

  which is modeled by us as being exchangeable. At the beginning of the sequence we have the training sample T=((X_-t+1,Y_-t+1), ,(X_0,Y_0)), of size t 1, followed by the calibration sample ((X_1,Y_1), ,(X_n,Y_n)), of size n 1, and the sequence of future observables  X_n+i,Y_n+i) _i 1. In applications, the available data is randomly split into the training and calibration samples, hence the name split conformal prediction, also known as the inductive case of conformal prediction. The data exchangeability assumption allows us to conveniently place the training sample at the beginning of the sequence. Let T = (T) be the smallest sub-formula-field of F with respect to which the training sample is measurable.

@definition #dfn-score Dfn
  A conformity function is a mapping : R^d Y R such that (x,y)= (x,y, ,  ;) is T-measurable for every x R^d and every y Y. The sequence of conformity scores  _i _i 1 associated with a conformity function formula is defined by S_i( )= (X_i( ),Y_i( ), ). We say that a conformity function formula is regular with respect to a specific data sequence if there are no ties among the corresponding conformity scores  _i _i 1 almost surely.

  Note that the regularity of a specific conformity function formula is contextual, being inherently dependent on the distribution of the underlying data sequence. Technically, we can always avoid ties among the sequence of conformity scores almost surely by introducing a properly constructed ancillary tie-breaking sequence.

@example #ex-scores Ex
  In regression problems, let : R^d R be a regression function estimator. A standard choice [@papadopoulos; @lei] is to use the conformity function (x,y, )=|y- (x, )|. Conformalized quantile regression [@romano] is a widely adopted alternative. For p [0,1], let _p(x)=  ,  R:P(Y_1 y X_1=x  p  be the conditional pth quantile function and suppose that we have an estimator _p: R^d R of _p. Choose 0<p_ lo p_ hi<1 and define the conformity function (x,y, ) =  ,  _p_ hi(x, )-y,y- _p_ lo(x, ) . The choice of p_ lo and p_ hi is discussed in [@romano]. In classification problems, let _ : R^d [0,1] be a classification algorithm outputting probabilities for each one of the class labels =1, ,L. In this classification case, we can take our conformity function to be (x,y, ) = 1- _y(x, ).

  Conformity functions are agnostic to the choice of the specific models or algorithms used to construct formula, _p, and formula in Example [#ex-scores]. The intuition is that the associated conformity scores measure the ability of the model to make accurate predictions on the calibration sample, whose information is not used in the model´s training process, and the assumed data sequence exchangeability transfers this assessment of the model's predictive capacity from the calibration sample to the sequence of future observables. The following result is proved in the Appendix.

@lemma #lmm-xchscr Lmm
  Under the data exchangeability assumption, the sequence of conformity scores  _i _i 1 is exchangeable.

  For a real number t, let t =  ,  Z:t k  and t =  ,  Z:k t  denote the ceiling and the floor of t, respectively.

@definition #dfn-cpset Dfn
  For a regular conformity function formula, denote the associated ordered calibration sample conformity scores by S_(1),S_(2), ,S_(n). Let 0< <1 be a specified nominal miscoverage level satisfying (1- )(n+1) n, in which case we say that the pair (n, ) is feasible. Define the random conformal prediction set D^( )_n: R^d A by

  D^( )_n(x, ) =   Y: (x,y, ) S_( (1- )(n+1) )( )  ,

  for a suitable formula-field of subsets of Y denoted by A. We use the notation D^( )_n(x)=D^( )_n(x, ,  ;).

@example #ex-intervals Ex
  Let s=S_( (1- )(n+1) )( _0), for an outcome _0. It follows from Definition [#dfn-cpset] and the definitions in Example [#ex-scores] that for a future vector of predictors x^* R^d the observed conformal prediction sets have the forms: D^( )_n(x^*)~=~( (x^*)- s, (x^*)+ s), for the standard conformity function, D^( )_n(x^*)=( _p_ lo(x^*)- s, _p_ hi(x^*)+ s), for conformalized quantile regression, and D^( )_n(x^*)=   1, ,L : _y(x^*) 1- s , for classification.

  The first major consequence of Lemma [#lmm-xchscr] is the classical marginal validity property [@papadopoulos; @lei] of the conformal prediction sets introduced in Definition [#dfn-cpset]. This property can be described briefly as follows. For a regular conformity function formula, using the notations and conditions in Definition [#dfn-cpset], the distributional symmetry expressed in Lemma [#lmm-xchscr] and the fact that we have no ties almost surely among the sequence of conformity scores, ensure that, for every i 1, the conformity score S_n+i for a future random pair (X_n+i,Y_n+i) is uniformly ranked among the ordered calibration sample conformity scores: P(S_n+i S_(j))=j/(n+1), for j=1, ,n. By choosing j= (1- )(n+1), noting that t t <t+1, for every t R, and considering that Y_n+i D^( )_n(X_n+i) if and only if S_n+i S_( (1- )(n+1) ) (as per Definitions [#dfn-score] and [#dfn-cpset]), we have the marginal validity property:

  1 - P(Y_n+i D^( )_n(X_n+i)) < 1 - + 1n+1 ,. eq-mvp

## Empirical coverage distribution

@definition #dfn-coverage Dfn
  Using the notations and conditions in Definition [#dfn-cpset], let  _i _i 1 be a sequence of coverage indicators defined by Z_i=1, if Y_n+i D^( )_n(X_n+i), and Z_i=0, otherwise. The empirical coverage of a batch of m 1 future observables is the random variable C^(n, )_m=(1/m) _i=1^m Z_i.

  In general, the coverage indicators Z_i are dependent random variables, since for all future observables the corresponding conformal prediction sets in Definition [#dfn-cpset] are defined in terms of the same calibration sample conformity score S_( (1- )(n+1) ). This would still be the case even if we had started with the stronger assumption of an independent and identically distributed data sequence. The interesting fact is that Definition [#dfn-coverage] inherits through Lemma [#lmm-xchscr] the distributional symmetry implied by the data exchangeability assumption, giving us the following result, proved in the Appendix.

@theorem #thm-finite Thm
  Under the data exchangeability assumption, for a regular conformity function, the sequence of coverage indicators  _i _i 1 is exchangeable and m C^(n, )_m is distributed as a Beta-Binomial( (1- )(n+1) , (n+1) ) random variable, to the effect that the distribution of the empirical coverage is given by

  P (C^(n, )_m= km ) = mk , n! ,(k+ (1- )(n+1) -1)! ,(m-k+ (n+1) -1)!( (1- )(n+1) -1)! ,( (n+1) -1)! ,(m+n)! ,,

  for k=0,1, ,m, and every future batch size m 1.

  By symmetry, Definition [#dfn-coverage] and the exchangeability of the sequence of coverage indicators established in Theorem [#thm-finite] yield that E[C^(n, )_m]= E[Z_1]=P(Y_n+1 D^( )_n(X_n+1)). Consequently, we can interpret the marginal validity property ([eq-mvp]) as partial information about the distribution of the empirical coverage. Specifically, as an inequality constraint on the expectation of C^(n, )_m. The following result, proved in the Appendix as a direct consequence of Theorem [#thm-finite] and de Finetti's representation theorem, identifies the distribution of the almost sure limit of the empirical coverage C^(n, )_m when the future batch size m tends to infinity.

@theorem #thm-limit Thm
  Under the data exchangeability assumption, for a regular conformity function, the empirical coverage C^(n, )_m converges almost surely, when the future batch size tends to infinity, to a random variable C^(n, )_ with distribution Beta( (1- )(n+1) , (n+1) ).

## Calibration sample size and concluding remarks

In applications, we typically use a trained model to construct a large number of prediction intervals and Theorem [#thm-limit] gives us a criterion to determine the minimum calibration sample size required to control the empirical coverage C^(n, )_ of an infinite batch of future observables. Given a nominal miscoverage level formula, we specify an >0 and a tolerance probability 0< <1, looking for the smallest calibration sample size such that the empirical coverage C^(n, )_ of an infinite batch of future observables is within formula of 1-, with a probability of at least formula. Formally, recalling from Definition [#dfn-cpset] that a feasible pair (n, ) satisfies (1- )(n+1) n, which is equivalent to saying that the integer n (1- )/, the minimum required calibration size is given by

n_0 =   (1- )/ : P ( |C^(n, )_ - (1 - ) | < )  .

Table [#tab-uct] gives the values of the minimum required calibration sample size n_0 for different values of formula, formula, and formula. That an understanding of the distribution of the empirical coverage is necessary to determine the minimum required calibration sample sizes in applications of split conformal prediction was first discussed in [@angelopoulos]. The calibration sample sizes presented in [@angelopoulos] are slightly larger than the corresponding values in Table [#tab-uct]. In the repository [@githubcoverage] we have the R [@R] code used to determine the calibration sample sizes in Table [#tab-uct] and a comparison with the corresponding values given in [@angelopoulos]. Repository [@githubcoverage] also contains a simulation illustrating the results in Theorems [#thm-finite] and [#thm-limit].

@table #tab-uct Universal coverage tolerance table for split conformal prediction. For a nominal miscoverage level formula, an >0, and a tolerance probability formula, the table entries are the minimum required calibration sample sizes such that the empirical coverage C^(n, )_ of an infinite batch of future observables is within formula of 1-, with a probability of at least formula, according to Theorem [#thm-limit].
  Item | Value
  converted | table
