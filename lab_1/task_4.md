From observing in my output, the real alpha converges much faster to the optimal.
Meanwhile the average converges much slower to the optimal.
The important distinction however can be seen if we plot the values, the real alpha
would be much more chaotic, while the averaged one is much smoother.

It also has come to my attention that you do not feed that averaged alpha back to the policy, so not:
double policy_result = apply_policy(packet_class, alphas_sum / episode);
instead we just log it. Otherwise we would have an overshooting behavior, where both the real and everaged
alphas overshoot the optimal and get pulled back to it and so on.
