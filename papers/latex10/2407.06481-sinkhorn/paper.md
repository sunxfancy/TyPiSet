@import figures
@import tables
@import listings
@article

# Sinkhorn algorithms and linear programming solvers for optimal partial transport problems
@author Yikun Bai
@abstract In this note, we generalize the classical optimal partial transport (OPT) problem by modifying the mass destruction/creation term to function-based terms, introducing what we term "generalized optimal partial transport" problems. We then discuss the dual formulation of these problems and the associated Sinkhorn solver. Finally, we explore how these new OPT problems relate to classical optimal transport (OT) problems and introduce a linear programming solver tailored for these generalized scenarios.

## Notation and assumptions

- R=(- , ), R_+=[0, ), R_++=(0, ).
- formula: A non-empty convex open subset of R^d for some d N.
- c: ^2 R_+: A lower semi-continuous function, referred to as the "<i>cost function</i>" in this note. Given a topological set E, f: E R is said to be lower-semi continuous at x E if the following holds: Pick x_n x (where the convergence is determined by the topology of E), then  _{n}f(x_n)  f(x).
- P( ): The set of all probability measures defined on formula.
- M_+( ): The set of all positive Radon measures defined on formula.
- M( ): The set of all Radon measures defined on formula.
- C_0( ): set of all C_0 functions. In particular, it is defined as C_0( ):= {f:     {R}, f { is continuous},   {compact set} K  , s.t. f(x)=0,  x  K }.
- formula: A element in P( ^2) or M_+( ^2).
- ,: elements in P( ) or M_+( ).
- _1, _2: ^2: Canonical projections defined on ^2. Specifically, _1((x,y)) = x and _2((x,y)) = y.
- f_ #: The push-forward of measure formula by a function f:. Specifically, f_ # (A) = (f^-1(A)) for any Borel set A.
- _1, _2: _1 = ( _1)_ # is the first marginal of formula. _2 is defined similarly.
- =: Indicates that two measures are equal. For each Borel set A, (A) = (A), or equivalently, for each test function C_0, we have    d  =    d .
- formula: Indicates that formula is dominated by formula. Specifically, for each Borel set A, (A) (A). Equivaletly, for each test function C_0( ), 0, we have     d       d .
- ( , ):=  P( ^2) : _1 = , _2 =  .
- _ ( , ) :=   M_+( ^2) : _1 , _2  .
- _ ^ ( , ) :=   M_+( ^2) : _1 , _2 , | | =  , where [0,  | |, | | ].
- Supp( ), Supp( ): The support sets of formula and formula.
- L: The Lebesgue measure defined on formula.
- Continuous setting: In this case, we suppose = f d L and = g d L, where f, g L_1( ).
- Discrete setting: In this case, we suppose = _i=1^n p_i _x_i and = _j=1^m q_j _y_j, where n, m N and p_i, q_j > 0 for all i, j. We denote X =  _i : i [1:n]  and Y =  _j : j [1:m] .
- dx, dy: dx is a reference measure in formula such that dx, and similarly, dy is a reference measure in formula such that dy. Both are set to be probability measures. <i>Typically, we assume </i> d /dx, d /dy are L_1 functions.
- dxdy = dx dy: The product measure of dx and dy, defined as the reference measure on ^2.
- d dx, d dy: Density functions of formula and formula with respect to dx and dy, respectively.
- Inner product and integration: In this note, we use the following identity:   f d  =  (f) =   f,    , where f is a measurable function defined on formula.
-  |  |_TV: Total variation norm defined by:  |  |_{TV} =   d| |, where | | = _+ + _-, and _+, _- are the unique measure decomposition of the signed measure M( ).
- = d d + ^: The Lebesgue decomposition of formula. By classical measure theory, this decomposition is unique.
- formula: Indicates that formula is absolutely continuous with respect to formula.
-  |  |,  |  |: Total masses of formula and formula, respectively.  |p |,  |q | are defined similarly.
- KL( ): The Kullback-Leibler (KL) divergence between formula and formula. See  :kl.
-  | -  |_TV =  | -  |_TV, P | -  |_TV =  | -  |_PTV: Total variation and partial total variation between formula and formula. See  :tv and  :ptv.
- f, D_f: f is an entropy function, and D_f is the corresponding f-divergence.
- f'_ = _x f(x)x R    : The growth rate of f at infinity.
- _A, where A: indicator function such that _A(x)=0 if x A and _A(x)= elsewhere.
- (E, E^*): E is a convex set, and E^* is its dual space. The dual pairing is defined by: (x, x^*)   x^*(x) =   x, x^*      {R}.
- > 0: A constant used in the OPT problem  :opt_1.
- _1, _2: R_+: Positive bounded functions.
- [0,  | |, | | ]: A constant used in the MOPT problem  :mopt.
- > 0: A constant used in the entropic OPT problem  :egopt.
- K = e^-c/
- |_A, where A: The restriction of the measure formula on set A. Specifically,  |_A(B) =  (B   A) for all Borel sets B.
- |_A, where A: The restriction of the function formula on A. Specifically,  |_A(x) =  {cases}  (x) &  {if } x   A   0 &  {elsewhere}  {cases}. Note, the above definition can be equivalently redefined as   _A:A   {R} with _A(x)= (x), x A. In this note, for conveneince, we to not distinguish these two formualations.
- x y, xy where x,y are vectors or matrices with same shape: Point-wise multiplication/division.
- 1_n: a n 1 vector where entry is 1. Similarly, we can define 1_m, 1_n m, 0_n,0_m.

## Outlines

In section [sec-background], we introduce the foundational concepts of f-divergence, unbalanced optimal transport, and various optimal partial transport problems. Section [sec-opt] presents the formulations of new optimal partial transport problems, their entropic versions, and the corresponding dual forms. Section [sec-sinkhorn] discusses the Sinkhorn algorithms tailored for these new OPT problems. In section [sec-lp], we explore the relationship between the generalized OPT problems and classical OT problems, including discussions on the linear programming solver adapted for generalized OPT problems. Section [sec-mopt] is dedicated to examining both the Sinkhorn and linear programming solvers for mass-constrained OPT problems.

## Background

### Entropy Function and f-Divergence

An <b>entropy function</b> f: R R     is lower semi-continuous, convex, and its domain D(f) :=   : f(x) <   is contained within [0, ) and intersects (0, ). The growth rate of f at infinity is defined as:

f'_ = _x f(x)x R    .

Given measures , M( ) with the Lebesgue decomposition = d d + ^, the  -divergence is defined by:

D_f( ) := _ f ( d d ) d + f'_ | ^ |,

assuming the convention 0 = 0.

@example #ex-entropy_func Example
  We consider the following examples of entropy functions:

  - <b>Kullback-Leibler (KL) Divergence:</b> f(s) = f_{KL}(s) := s  (s) - s + 1 &  {if } s > 0   1 &  {if } s = 0     &  {if } s < 0 . Here, (f_KL)'_ =, and the KL divergence is: KL(    ) :=     ( {d }{d } )  {d }{d } d  -  |  | +  |  | &  {if }           &  {otherwise} , with (0) 0 = 0 assumed.
  - <b>Total Variation:</b> f(s) = f_{TV}(s) := |s - 1| &  {if } s   0     &  {if } s < 0 , where (f_TV)'_ = 1, and the total variation divergence is:  |  -   |_{TV} :=  _{ } d|  -  |,
  - <b>Partial Total Variation:</b> f(s) = f_{PTV}(s) := 1 - s &  {if } s   [0, 1]     &  {if } s < 0  { or } s > 1 , with (f_PTV)'_ =. The corresponding divergence is termed "partial total variation divergence":  | -  |_{PTV} :=  |  -   |_{TV} =  |  | -  |  | &  {if }           &  {otherwise} ,
  - <b>Equality Constraint Divergence:</b> f(s) =  _{ {1 }}(s) := 0 &  {if } s = 1     &  {otherwise} , where ( _ 1 '_ =. The associated divergence is termed <b>equality-constraint divergence</b>:  _{=}(    ) := 0 &  {if }   =       &  {otherwise} ,
  - <b>Non-constraint Divergence Function:</b> f(s) =  {0}(s) := 0, with ( 0)'_ = 0, the associate divergence, termed "D_ 0", is: D_ {0}(    ) = 0, Note, 0 does not meet classical entropy function conditions as it does not ensure D( 0) [0, ).
  - <b>Partial-Transportation Constraint Divergence Function:</b> f(s) =  _{[0,1]}(s) = 0 &  {if } s   [0, 1]     &  {if } s < 0  { or } s > 1 , where ( _[0,1])_ =. The corresponding divergence, termed "_", is:  _ (   ) = 0 &  {if }           &  {otherwise} .

@remark Remark
  It is straightforward to verify, f_PTV=f_TV+ _[0,1], and thus,

  PTV( )= | -  |_TV+ _ ( ).

### Optimal Transport and Optimal Partial Transport

Optimal transport (OT) problems, as studied in [@villani2021topics; @Villani2009Optimal], seek the most cost-efficient way to transfer mass between two probability measures. Specifically, given , P( ), the OT problem is defined as:

OT( , ) := _ ( , ) _ ^2 c(x, y) d (x, y) = _ ( , ) c,

Classical OT theory ensures the existence of a minimizer, as c is lower semi-continuous, allowing the substitution of formula with formula.

In a discrete setting, where = _i=1^n p_i _x_i and = _j=1^m q_j _y_j, which are discrete probability measures, the problem becomes:

OT( , ) := _ (p, q) c,

Here, c R^n m with c_i,j = c(x_i, y_j) for all i, j, and (p, q) =   R_+^n m: 1_m=p, ^ 1_n=q .

The problem  :ot,  :ot_discrete is referred to as the <b>balanced optimal transport problem</b> because it requires  |  | =  |  |. In an unbalanced setting, where , M_+( ) may not be equal, the problem  :ot can be generalized as follows:

UOT( , ; D_f_1, D_f_2) := _ M_+( ^2) c, + D_f_1( _1 ) + D_f_2( _2 ) ,

where D_f_1, D_f_2 are f-divergences defined in  :D_f.

@remark #eq-ot_2 Remark
  When D_f_1, D_f_2 = _=, the above formulation reverts to the balanced OT  :ot when  |  | =  |  |, and to formula otherwise. Thus,  :ot can be redefined as:

  OT( , ) := _ M_+( ^2) c, + _=( _1 ) + _=( _2 ) = _ ( , ) c, & if  |  | =  |  |    & otherwise .

  A specific class of unbalanced optimal transport, termed <b>optimal partial transport</b> and discussed in [@caffarelli2010free; @Piccoli2014Generalized; @figalli2010optimal; @figalli2010new], is formulated by setting D_f_1, D_f_2 = TV:

  OPT( , ; ) &:= _ M_+( ^2) c, + ( TV( _1 )+TV( _2 ) )    &= _ _ ( , ) c, + ( | - _1 | +  | - _2 |)    &= _ M_+( ^2) c, + (PTV( _1 ) + PTV( _2 ))

  where

  

  Additionally, an equivalent formulation of  :opt_2, termed "<b>mass-constraint optimal partial transport</b>", is proposed in this paper:

  MOPT_ ( , ) := _ _ ^ ( , ) c,

  where [0,  | |, | | ],

  

  Optimal partial transport problems  :opt_1,  :mopt admit a minimizer.

## A Generalized Version of the OPT Problem

In this section, we assume _1, _2: R_+ are measurable, bounded functions. We introduce the generalized OPT problem defined as:

GOPT( , ; _1, _2) := _ M_+( ^2) c, + TV( _1 _1 _1 )   + TV( _2 _2 _2 )  

where PTV( _1 _1 _1 ) = PTV( _1 _1 _1 ) + _ ( _1 ), and PTV( _2 _2 _2 ) is defined similarly.

We refer to TV( _1 _1 _1 ) (or similarly for PTV) as the "<i>first penalty term</i>" and TV( _2 _2 _2 ) (and similarly for PTV) as the "<i>second penalty term</i>". Intuitively, _1(x) models the penalty of mass destruction/creation on the source measure formula at point x, _2(y) models the penalty of mass destruction/creation on formula at point y.

@remark Remark
  When _1 = _2, this formulation reduces to the classical OPT problem as defined in  :opt_1.

@remark #rk-partial_transport Remark
  Unlike the classical OPT problem  :opt_1 and  :opt_2, in this formulation, when selecting TV( _1 _1 _1 ) and TV( _2 _2 _2 ), we are not restricted to searching within _ ( , ) in M_+( ^2). For instance, consider = _0 and = _0 + _1 with _1 0 and _2 100. The optimal transportation plan, denoted by formula, would be _(0,0) + _(1,1), yielding a zero cost in  :gopt. However, _1 = _0 + _1 _0 =.

  <i>In the rest of this note, we will use </i> cases A  B cases to denote the cases A  or   B cases for simplicity.

### Entropic Regularization

Given M_+( ^2), if dxdy, the negative entropy term is defined as:

-H( ) &:= _ ^2 ( ( d dxdy )-1 ) d dxdydxdy = KL( dxdy) - 1.

If dxdy, we emphasize the difference by still using d dxdy dxdy in the definition to indicate that d dxdy dxdy d in this case.

With a chosen > 0, we define the entropic (generalized) optimal transport problems based on  :gopt:

EGOPT( , ; _1, _2, ) &:= _ M_+( ^2)   dxdy c, - H( ) + TV( _1 _1 _1 )    PTV( _1 _1 _1 ) + TV( _2 _2 _2 )    PTV( _2 _2 _2 )    &= _ M_+( ^2)   dxdy - KL( K) + TV( _1 _1 _1 )    PTV( _1 _1 _1 ) + TV( _2 _2 _2 )    PTV( _2 _2 _2 ) + constant.

where in  :egopt, K is defined as K := e^-c/. The equation follows from the fact:

KL( | Kdxdy) &= ( ( d Kdxdy ) - 1 ) d dxdydxdy +  |Kdxdy |    &= ( ( d dxdy ) - 1 ) d dxdydxdy + c(x,y) d +  |Kdxdy |    &= 1 (-H( ) + c, ) +  |Kdxdy |.

As  |Kdxdy | is a non-negative constant, independent of formula, it is disregarded in further discussions.

@remark Remark
  Rigorously speaking, whether in the general entropic unbalanced OT case or in the entropic GOPT, setting = 0 does not guarantee equivalence between the entropic and the original versions since the optimal solution in the original version might not satisfy dxdy. The convergence of the minimizer of EGOPT  :egopt to a minimizer in GOPT  :gopt under general conditions remains an open question.

  However, if a minimizer in  :gopt is absolutely continuous with respect to dxdy and formula is finite, as 0, the minimizer of EGOPT converges to this minimizer of GOPT, as shown in [@chizat2018scaling].

### Dual formulation of entropic (generalized) OPT problems

In this section, we introduce the dual formulation of the entropic (generalized) OPT problem defined in  :egopt, which equal the original problems (up to a constant):

&Dual-EGOPT( , ; _1, _2)    &= _ L^ ( ,dx)   - (e^ -1)K,dxdy + +

where

and S( _2,dy) is defined similarly.

The rest of this section is the derivation of this formulations (in particular, see Remark [#rk-dual_form]) and related basic concepts. The main idea is based on [@chizat2018scaling] and related concepts.

We first setup some notations and settings. Since dxdy in EGOPT problem. We have _1 dx and _2 dy. Thus we can write _1= _1dx dx, _2= d _2dydy and can use r= _1dx to represent _1, where r L_1( ,dx) and similar to _2.

#### Background: convex function, conjugate, dual formulation.

Let (E,E^*) be a pair of convex Hausdorff topologically paired vector spaces, so that the elements of each space can be identified with a continuous linear functional on the other. We refer to [@rockafellar1967duality] for details. The topological pairing is the bi-linear form:

(E,E^*) (s,s') s,s' R

@example Example
  (L_1( ,dx),L_ ( ,dx)) is such a topologically paired vector space. In particular, we have: (L_1( ,dx))^* = L_ ( ,dx) and (L_ ( ,dx))^* L_1( ,dx). Additionally, the topological pairing is defined by:

  f,g = _ fg dx

@example Example
  ( R^d, R^d) is another instance of topologically paired vector spaces. Specifically, ( R^d)^* = R^d. The topological pairing can be described by:

  s, s' = _i=1^d s_i s'_i

  A function f: E R = [- , ] is termed a convex function if it satisfies:

  f((1- )x + y) (1- )f(x) + f(y)

  for all x, y E and [0,1]. The domain of f, denoted D(f), is:

  D(f) =   E f(x) <  .

  f is a proper function if D(f)   > -  .

  The convex conjugate of a function f: E [- , ], denoted as f^*: E^* [- , ], is defined as:

  f^*(s') = _x E x, s' - f(x)

@example #eq-f_KL Example
  The entropy functions defined in previous examples have the following convex conjugates:

  f_KL^*(s') &= (s') - 1    f_TV^*(s') &= (s', -1) & if s' 1    & if s' > 1    f_PTV^*(s') &= (s', -1)    ^*_ 0 s') &= s'    0^*(s') &= _ 0     _[0,1]^*(s') &= 0 & if s' 0    s' & if s' 0

@example #eq-Df Example
  Let E = L_1(X, dx) and E^* = L_ (X, dx). Consider the mapping

  E r D_f(r dx ) := f( rd /dx), + f'_  | (r dx)^  | R    ,

  where f is an entropy function.

  According to [@chizat2018scaling], this mapping is a proper convex, weakly lower-semi continuous function in L_1(X, dx). Its conjugate is given by

  E^* D_f^*( dx ) := f^*( ), + _ f_ ' , dx .

  Thus, we have the following:

  - Let E = L_1( ^2, dxdy) and E^* = L_ ( ^2, dxdy), we have: KL^*(  dxdy   K dxdy) =   (e^{ { }{ }} - 1)K, dxdy  
  - Let E = L_1( , dx) and E^* = L_ ( , dx). Consider the mapping: r   TV( _1r dx    _1  ). First, it is proper convex since r'   TV(r' dx    _1  ) is a proper convex function, and E_1   r   r' =  _1 r   E_1 is a linear operator. By Lemma [#lem-TV], its conjugate, denoted as TV^*( _1 dx _1 ), is given by: TV^*(   _1 dx    _1  ) =    ( , - _1),     &  {if }      _1, dx {-a.s.};   = 0, dx _{ _1=0} {-a.s.}     &  {elsewhere} Similarly, replace TV with PTV, we have: PTV^*(   _1 dx    _1  ) =    ( , - _1),     &  {if }   = 0, dx _{ _1=0}     &  {elsewhere} In addition, by Lemma [#lem-PTV], we have:  {PTV}^*(   _1 dx    _1  ) =    ( , - _1),    
  - Let E = L_1( , dx) and E^* = L_ ( , dx). We have:  ^*_{=}(  dx    ) &=    ,       D_{ {0}}^*(  dx    ) &= 0 &  {if }     0, dx {-a.s.}    &  {elsewhere}    ^*_{ }(  dx    ) &=    ( , 0),    

@lemma #lem-TV Lemma
  We claim  :TV* holds.

@proof
  From  :Df*, we have for each ' L_ ( , dx):

  TV^*( ' dx _1 ) := _r ( _1 r ', dx - TV( _1 r dx _1 ) ) = ( ', -1), _1 + _ 1( '), dx

  Let _1 =  : > 0  and _2 =  : = 0 . For each function r E, let r _ _1, r _ _2 denote the restriction of r on _1 and _2 respectively, and the restriction of measure is defined similarly.

  We have:

  TV^*( _1 dx _1 ) &= _r ( r , dx - TV( _1 r dx _1 ) )    &= _r ( (r _ _1 + r _ _2) , dx - TV( _1 r _ _1 dx _1 ) )    &= _r _ _1 ( r _ _1 , dx - TV( _1 r _ _1 dx _1 ) ) + _r _ _2 r _ _2 , dx    &= TV^* ( _ _1 _1 _ _1 dx _1 )_B_1 + _r _ _2 r _ _2 , dx _B_2

  where we use the convention 00 = 1 for the notation _ _1 _1 _ _1.

  It is straightforward to verify B_1, B_2 -.

  Case 1: If dx _ _2(  0  > 0, then B_2 =.

  Case 2: If dx _ _1(  > _1  > 0, then we have:

  B_1 _ 1 _ _1 _1 _ _1, dx _ _1 -  | _1  | = .

  Case 3: If _1, dx-a.s., and = 0, dx _ _1=0-a.s., then:

  B_1 = ( , - _1), , B_2 = 0

  Thus, we complete the proof.

  Next, we introduce the sub-differential operator of a convex function f:

  

@lemma #lem-product_space Lemma
  Given topological pairs (E_1, E_1^*) and (E_2, E_2^*), it is a well-known result that (E_1 E_2, E_1^* E_2^*) defines a topological pair with the pairing

  (E_1 E_2, E_1^* E_2^*) ((x_1, x_2), (x_1^*, x_2^*) ) x_1, x_1^* + x_2, x_2^* .

  If E_1 x_1 f_1(x_1) and E_2 x_2 f_2(x_2) are two functions, then (f_1 f_2)^* = f_1^* f_2^*. In addition, if f_1 and f_2 are convex functions, then f_1 f_2 is convex.

  The proof directly follows from the definition of convexity and conjugate functions.

@lemma #lem-PTV Lemma
  We claim that the function r D( _1 r dx _1 ) is a proper, lower-semi continuous, convex function. In addition, PTV^* is given by  :PTV*.

@proof
  We can split the space formula into _1 =  : _1 > 0  and _2 =  : _1 = 0 . Then,

  PTV( _1 r dx _1 ) &= PTV( _1 r dx _1 ) + _ (r dx )    &= PTV( _1 r _ _1 dx _1 _ _1)_A_1 + _ (r _ _2dx _ _2)_A_2

  The mappings r _ _1 A_1 and r _ _2 A_2 are proper, convex, weakly lower semi-continuous functions. Thus, PTV( _1 r dx _1 ) is proper, convex, and weakly lower semi-continuous.

  In addition, its conjugate is given by

  PTV^*( _1 dx _1 ) &= PTV^*( _1 _ _1 _1 dx _ _1) + _ ^*( _ _2 _ _2)    &= _ _1 ( , - _1) d + _ _2 ( , 0) d    &= ( , - _1),

  and this completes the proof.

  Given topological pairs (E_1, E^*_1) and (E_2, E^*_2), suppose A: E_1 E_2 is a continuous linear operator. Its dual operator A^*: E^*_2 E_1^* is a continuous linear operator such that

  

@example #ex-A Example
  Consider (E_1 = L_1( ^2, dxdy), E_1^* = L_ ( ^2, dxdy)) and (E_2 = L_1( , dx) L_1( , dy), E^*_2 = L_ ( , dx) L_ ( , dy)). For (E_2, E_2^*), the topological pairing is defined by:

  ( ( d _1dx, d _2dy ), ( , ) ) := d _1dx, dx + d _2dy, dy .

  The following is a linear continuous mapping:

  E_1 d dxdy A ( d dxdy ) = ( _1dx, _2dy ) E_2,

  then its dual operator A^* is defined by:

  E_2^* ( , ) A^*( , ) = E_1^*.

  Next, we introduce the following celebrated theorem in convex analysis:

@theorem Rockafellar Theorem, [Theorem 3, [@rockafellar1967duality], [Theorem A.1, [@chizat2018scaling]]
  Given topological pairs (E_1, E_1^*) and (E_2, E_2^*), a linear continuous mapping A: E_1 E_2 with its dual operator A^*: E_2^* E_1. Suppose F: E_1 [- , ] and G: E_2 [- , ] are proper, lower semi-continuous functions. In addition, there exists x Dom(F) such that G is continuous at Ax.

  Then the following strong duality holds:
  Moreover, the infimum is attained by some x_1. If x_2^* E_2^* is a maximizer, there exists a minimizer x_1 E_1 such that
  Ax_1 G^*(-x_2^*) and A^* x_2^* F(x_1).

@remark #rk-dual_form Remark
  Now we discuss the derivation of  :egopt_dual. Apply (E_1, E_1^*), (E_2, E_2^*), operator A, defined in Example [#ex-A], set F, G as

  E_1 d dxdy & F ( d dxdy ):= KL( Kdxdy)    E_2 ( d _1dx, d _2dy ) & G ( d _1dx, d _2dy ):= TV( _1 _1 _1 )   PTV( _1 _1 _1 ) + TV( _2 _2 _2 )   PTV( _2 _2 _2 ) .

  Then, by lemma [#lem-product_space] and the convex conjugate functions  :TV*,  :PTV*, we have the convex conjugate functions F^*, G^* as:

  E_1^* F^*( ) &= (e^- / - 1) K, dxdy    E_2^* ( , ) G^*( , ) &= TV^*( _1 _1 )    PTV^*( _1 _1 ) + TV^*( _2 _2 )    PTV^*( _2 _2 )    &= ( , - _1), + ( , - _2), + _ S^-(- _1, dx)    0 + _ S^-(- _2, dy)    0

  where

  S^-(- _1, dx) :=   - _1, dx- a.s.; = 0, dx _ _1=0 - a.s. ,

  and S^-(- _2, dy) is defined similarly.

#### Alternative dual optimization

By [@chizat2018scaling] (or Theorem [thm-dual]), suppose ( , ) is a maximizer for the dual problem  :egopt_dual, then the corresponding minimizer can be obtained by = e^ K e^ dxdy.

It remains to find optimal dual variations , in the dual problem  :egopt_dual. Given formula, we will find the optimal formula. First, we set u = e^ / , v = e^ / , Kv = K(x, )v( ), dy , K^ u = K( , y) u( ), dx.

We choose the TV( _1 _1 _1 ) term, then optimizing formula is equivalent to

By the first-order derivative method, combined with the fact that - _1, dx- a.s. and = 0, dx _ _1=0 - a.s., we obtain the optimal formula (or u) given by:

u(x) &= ( / ) = clip ( d dx, [e^- _1/ , e^ _1/ ] Kv )^ prox_TV( _1 | _1 )/ ^KL(Kv)(x)Kv(x) = clip ( d /dxKv(x), [e^- _1/ , e^ _1/ ] ),

where clip(a, [a_1, a_2]) = cases a & if a [a_1, a_2]   a_1 & if a < a_1   a_2 & if a > a_2 cases, and prox_TV^KL is called the <b>proximal operator</b> for the KL divergence and the functional 1 TV( _1 _1 ):

In addition, the operator

Kv proxdiv^KL_F_1/ (Kv):= prox_F_1/ ^KL(Kv)Kv

is called the <b>proximal-divide operator</b>.

Similarly, when we choose the PTV( _1 ) term, formula (or u = e^ /) is updated by the corresponding proximal-divide operator:

u = proxdiv_ PTV( _1 _1 )/ ^KL(Kv) = ( d /dxKv, e^ _1/ ).

Similarly, for fixed formula (or u), the optimal formula (or v) is given by

v &= ( / ) = proxdiv^KL_TV( _2 | _2 )/ (K^ u) = clip ( /dyK^ u, [e^- _2/ , e^ _2/ ] ), & for TV( _2 _2 _2 )    v &= ( / ) = proxdiv^KL_ PTV( _2 | _2 )/ (K^ u) = ( /dyK^ u, e^ _2/ ), & for PTV( _2 _2 _2 ) .

### Relation between GOPT and classical OT problem

It has been studied that the classical OPT problem  :opt_1,  :opt_2 is equivalent to a classical balanced OT problem. By this relation, one can apply the linear programming solver in OT for the OPT problem. In this section, we extend this relation to GOPT  :gopt.

In particular, we choose PTV( _1 _1 _1 ) and PTV( _2 _2 _2 ) in GOPT, and we obtain:

GOPT( , ) = _ _ ( , ) c - ( _1 _2), + _1, + _2, _ constant .

Introduce an auxiliary point formula and let =    . We define c : ^2 R with

c(x, y) - ( _1(x) + _2(y)) & if (x, y) ^2   0 & elsewhere

In addition, define

Thus,  |  | =  |  |. By [@caffarelli2010free; @bai2022sliced], the following mapping:

is a well-defined bijection.

We claim the following:

@lemma #lem-opt_ot Lemma
  Consider the balanced OT problem:

  _ ( , ) _ ^2 c d

  Choose _ ( , ) and find formula by  :gamma_gamma_hat. We have that formula is a minimizer of  :ot_hat if and only if formula is a minimizer for  :gopt_1.

@proof
  We have:

  _ ^2 c d = _ ^2 (c - ( _1 _2)) d

  Since the mapping  :gamma_gamma_hat is a bijection, we have that formula is a minimizer for the OT problem  :ot_hat if and only if formula is a minimizer for the OPT problem  :gopt_1.

  In addition, it is straightforward to verify the following:

@lemma #lem-large_lambda Lemma
  In problem  :gopt_1, choose ' > 0, then for each optimal _ ( , ), we have (  - ( _1 _2) '  = 0.

@proof
  Pick an optimal _ ( , ) and let A =   - ( _1 _2) ' . Suppose ( A) > 0.

  We have _ A, thus _ A^c _ ( , ). In addition,

  c - ( _1 _2), - c - ( _1 _2), _ A^c = c - ( _1 _2), _ A '  | _ A | > 0

  This is a contradiction since formula is optimal.

@lemma #lem-large_lambda_2 Lemma
  In problem  :gopt_1, suppose | | | |. If for all (x, y) ^2, c - ( _1 _2) < - _1 for some _1 > 0, then for each optimal transportation plan formula, we have _2 =.

@proof
  Choose an optimal formula and suppose | | < | |. Then by [Lemma E.1 [@bai2024efficient]], there exists a ' ( , ) such that '_2 =, ', and '_1. Then we have:

  c - ( _1 _2), ' - c - ( _1 _2), = c - ( _1 _2), ' - - _1  | ' -  | < 0

  This is a contradiction to the fact that formula is an optimal transportation plan.

### Algorithms for GOPT problems

#### OPT problems in a discrete setting

Suppose = _i=1^n p_i _x_i and = _j=1^m q_j _y_j, where p > 0_n and q > 0_m for all i,j. We set dx = 1n _i=1^n _x_i and dy = 1m _j=1^m _y_j. Without loss of generality, we can redefine dx and dy as dx = _i=1^n _x_i and dy = _j=1^m _y_j since the (positive) scaling of reference measures will not change the OPT problems. In addition, we set _1 R_+^n and _2 R_+^m.

Finally, choose > 0. We adopt c R^n m as the cost function (matrix) in OPT problems and define K = e^-c/. The negative entropy is defined by -H( ) := _i,j ( ( _ij) - 1) _ij.

Then the generalized OPT  :gopt, the entropic version  :egopt, and the corresponding dual forms  :egopt_dual, can be written as follows:

GOPT( , ; _1, _2) = _ R_+^n m _i,j c_ij _ij &+ _i ( _1)_i |(p_i - ( 1_m)_i)|    _i ( _1)_i (p_i - ( 1_m)_i) + _  1_m p     &+ _j ( _2)_j |(q_j - ( ^ 1_n)_j)|    _j ( _2)_j (q_j - ( ^ 1_n)_j) + _  ^ 1_n q  EGOPT( , ; _1, _2, ) = _ R_+^n m _i,j c_ij _ij + _i,j ( ( _ij) - 1) _ij &+ _i ( _1)_i |(p_i - ( 1_m)_i)|    _i ( _1)_i (p_i - ( 1_m)_i) + _  1_m p     & -3em+ _j ( _2)_j |(q_j - ( ^ 1_n)_j)|    _j ( _2)_j (q_j - ( ^ 1_n)_j) + _  ^ 1_n q  Dual-EGOPT( , ; _1, _2, ) = _ R^n   R^m - _i,j (e^ _i + _j - 1) K_ij &+ _i (( _1)_i, _i) p_i    _i (( _1)_i, _i) p_i + _  - _1     &+ _j (( _2)_j, _j) q_j    _j (( _2)_j, _j) q_j + _  - _2 

#### Sinkhorn algorithm

The Sinkhorn algorithm aims to solve  :egopt_dual_discrete. In particular, set u = e^ / R^n and v = e^ / R^m. From the fact dx in the discrete setting, the alternative optimization steps  :tv_update_u (or  :ptv_update_u),  :tv_update_v (or  :ptv_update_v) become:

&u proxdiv^KL_TV( _1 | _1p)/ (Kv) = clip ( pKv, [e^- _1/ , e^ _1/ ] ) & for TV( _1 _1 _1 )    &u proxdiv^KL_ PTV( _1 | _1p)/ (Kv) = ( pKv, e^ _1/ ) & for PTV( _1 _1 _1 )    &v proxdiv^KL_TV( _2 | _2q)/ (K^ u) = clip ( qK^ u, [e^- _2/ , e^ _2/ ] ) & for TV( _2 _2 _2 )    &v proxdiv^KL_ PTV( _2 | _2q)/ (K^ u) = ( qK^ u, e^ _2/ ) & for PTV( _2 _2 _2 )

where "proxdiv" denotes the "<b>proximal-divide operator</b>".

In summary, the Sinkhorn algorithm is presented in Algorithm [alg-sinkhorn]. When solving the (entropic) GOPT problem, if we choose TV( _1 _1 _2 ) as the first penalty term, we apply  :tv_update_u_discrete as proxdiv_F_1; if we choose PTV( _1 _1 _2 ) as the first penalty term, we apply  :ptv_update_u_discrete as proxdiv_F_1. Similarly, we set proxdiv_F_2 accordingly.

:::code opt-Sinkhorn #alg-sinkhorn
in: c, , proxdiv_F_1, _F_2
out: formula
Initialize v = 1_m, K = e^-c/
u = proxdiv^KL_F_1(Kv) by  :tv_update_u_discrete or  :ptv_update_u_discrete
v = proxdiv^KL_F_2(K^ u) by  :tv_update_v_discrete or  :ptv_update_v_discrete
If (u,v) converge, break
(u_i K_ij v_j)_ij
:::

#### Linear programming

When we select PTV as the first and second penalty terms, based on the relation between GOPT and OT as discussed in Lemma  :opt_ot, we proceed as follows: Let c R^(n+1) (m+1) with

c_i,j - ( _1)_i - ( _2)_j & if i [1:n], j [1:m]    0 & elsewhere

Similarly, set p R^n+1, q R^m+1 with

p_i & if i [1:n]    _j q_j & if i = n+1    q_j & if j [1:m]    _i p_i & if j = m+1

The linear programming solver is given in Algorithm [alg-lp].

:::code opt-lp #alg-lp
in: c, p, q, _1, _2
out: formula
Compute c, p, q using  :c_hat,  :p_hat,  :q_hat
Solve the OT problem
^* = _ ( p, q) c,
Set ^*[1:n, 1:m]
:::

#### Extreme case

Suppose | | | |. We consider the following special optimal partial transport problem:

SOPT( , ) &:= _ _ ( , )  _2 = c,    &= _ M_+( ^2) c, + _ ( _1 | ) + _=( _2 | )

@remark Remark
  In the discrete case, we can apply the linear programming method  :lp to solve it. In particular, we set _1 0, _2 (c) + 1 in the PGOPT problem  :gopt_1. By Lemma [#lem-large_lambda_2], the optimal solution satisfies _2 = and _1.

  The entropic version of the above Special-OPT (up to a constant) is:

  ESOPT( , ) &:= _ M_+( ^2)  dxdy KL( K dxdy) + _ ( _1 | ) + _=( _2 | )

  By the convex-conjugate of _= and _ (see  :D_=*,  :D_<=*), we can derive the equivalent dual form:

  Dual-SOPT( , ) = _ L_ ( , dx)  L_ ( , dy) - e^ K, dxdy + ( , 0), + ,

@remark #eq-PTV_infty Remark
  The problem  :sopt and its entropic version  :esopt can be obtained by setting _1, _2 to extreme values in GOPT problems  :gopt, :egopt.

  Indeed, for each D, and let D^c =   , it is clear that as _1 on D, and _1 is fixed on D^c, we have:

  TV( _1 _1 ) & _=( _D _D)+ TV( _1 |_D^c _1 |_D^c)    PTV( _1 _1 ) & _=( |_D |_D) + PTV( _1 |_D^c _1 |_D^c)

  Similarly, by setting _1 = 0 on D, we obtain:

  TV( _1 _1 ) &= TV( _1 |_D^c _1 |_D^c)    PTV( _1 _1 ) &= _ ( , ) + PTV( _1 |_D^c _1 |_D^c)

  We choose PTV( _1 _1 _1 ) as the first penalty term and PTV( _2 _2 _2 ) as the second penalty term. Setting D =, and let _1 0, _2. Then we have  :egopt_dual becomes  :esopt-dual.

  It is straightforward to verify that the Sinkhorn iteration of  :esopt-dual in step is

  u = e^ := proxdiv_F_1(K v) = ( d /dxKv, 1_n ) = ( pKv, 1_n )    v = e^ := proxdiv_F_2(K^ u) = d /dyKv = qK^ u

## Related Work: Mass-Constrained Partial Transport Problem

The mass-constrained optimal partial transport (MOPT) problem is defined by  :mopt. In this section, we introduce the discrete version and related computations.

First, suppose = _i=1^n p_i _x_i and = _j=1^m q_j _y_j with [0, ( |p |,  |q |)], where  |p | = _i=1^n p_i and  |q | is defined similarly. Then the discrete version of  :mopt is defined by

MOPT( , ) := _ _ ^ (p, q) _i,j c_ij _ij

where _ ^ (p, q) :=   R_+^n m: 1_n q, ^ 1_m p, _ij =  .

By [@chapel2020partial], it can be solved by the following: Let c R^(n+1) (m+1), p R_+^n+1, q R_+^m+1 as

c_i,j & if i [1:n], j [1:m]    (c) + 2 + & if i = n+1, j = m+1    & elsewhere    p_i & if i [1:n]     |q | - & if i = n+1 1em q_j & if j [1:m]     |p | - & if j = m+1

where 0, > 0.

Then the OT problem

is equivalent to the MOPT problem  :mopt. formula is optimal for the above OT problem if and only if = [1:n, 1:m] is optimal for the MOPT problem  :mopt.

Thus, applying c, p, q in Algorithm  :lp returns the solution for the MOPT problem  :mopt_discrete.

The entropic regularization version of problem  :mopt_discrete (up to a constant) is defined as

EMOPT( , ) := _ _ ^ (p, q) KL( K)

where K = e^-c/ and > 0.

Note,

where C_1 =   R_+^n m: 1_m q , C_2 =   R_+^n m: ^ 1_n p , and C_3 =   R_+^n m: =  . C_1 and C_2 are convex, but not affine sets. C_3 is an affine set.

The entropic MOPT problem  :emopt_discrete can be solved by the following so-called Dykstra's algorithm [@bauschke2000dykstras]:

:::code mopt-Dykstra #alg-mopt
in: p, q, , c
out: formula
Initialization
^i 1_n x m
^(0) K  |K |
Main loop
k=0
k k+1
^(k) Proj_ C_i^KL( ^(k-1) ^i)
^i ^i ^(k-1) ^(k)
Break if ^(k) converges
:::

where for i=1,2,3,

is called the "<b>Bregman projection</b>" (which can be regarded the equivalent primal form of the proximal-divide operator discussed in  :tv_update_u) onto the convex set C_i. By [@benamou2015iterative], these projection operators are given by:

## Acknowledgement

The author thanks Dr. Soheil Kolouri (soheil.kolouri@vanderbilt.edu) for helpful discussion.

