@article
@page 595 842 52 1 12
@page 320 600 22 1 12

# From a Gaussian Integral to a Rotation
@author TyPiSet   /   Mathematical Typesetting
@affiliation Technical Note 02

## A normalized density

For a mean $\mu$ and a scale $\sigma > 0$, the total mass of a Gaussian density is one. The factor in front of the exponential follows from the integral in \eqref{eq:gauss}.

$$
\int_{-\infty}^{\infty} e^{-x^2}\,dx = \sqrt{\pi} \label{eq:gauss}
$$

Replacing the variable by \(u=(x-\mu)/(\sqrt{2}\sigma)\) gives the density below. The same normalization holds for every positive choice of scale.

\[
p(x) = \frac{1}{\sigma\sqrt{2\pi}} \exp\left(-\frac{(x-\mu)^2}{2\sigma^2}\right)
\label{eq:density}
\]

## Two independent coordinates

For independent standard normal coordinates, the joint density depends only on the squared distance $r^2=x^2+y^2$. More generally, the squared length of an $n$-dimensional vector is

$$ \lVert v\rVert^2 = \sum_{k=1}^{n} v_k^2 . $$

### A change of basis

In two dimensions the rotation through an angle $\theta$ has the following matrix.

$$
R(\theta) = \begin{pmatrix}
\cos\theta & -\sin\theta \\
\sin\theta & \cos\theta
\end{pmatrix}
\label{eq:rot}
$$

Since $R^\top R=I$, the transformation in \eqref{eq:rot} preserves length. The density obtained from the product of two standard copies of \eqref{eq:density} is therefore unchanged.
