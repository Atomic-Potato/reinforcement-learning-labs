We are given the following values:

N : number of job classes 4 
r: job reward r = (100, 50, 10, 1) 
λ: packet arrival rate 105pkts/s 
c × λ: channel capacity c = 1/2 
p: distribution p = (1/3, 1/12, 1/4, 1/3) 

And to solve the knapsack problem, we are essentially trying to achieve the following goal:
$$\max_{\underline{\mu}} \sum_{j=1}^{N} r_j p_j \mu_j \quad \text{subject to} \quad \sum_{j=1}^{N} p_j \mu_j \le c$$

and all we gotta do is find the optimal scalar threshold alpha for the follwing policy that solves the problem:
$$\mu_j^*(\alpha) = \begin{cases} 1 & \text{if } j \le \lfloor\alpha\rfloor \\ \alpha - \lfloor\alpha\rfloor & \text{if } j = \lfloor\alpha\rfloor + 1 \\ 0 & \text{otherwise} \end{cases}$$

So first of all we can only select the following probablities to stay within our limit c
p1 + p2 + 1/3 * p3 + 0 * p4 = c

which makes our optimal admission vector mu* (mu1, mu2, mu3, mu4) equal to (1, 1, 1/3, 0)
and so our optimal scalar alpha would be: 1 + 1 + 1/3 = 7/3
