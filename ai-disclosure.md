I used AI on this assignment for the following:

1. Helped me understand the assignment by breaking it into its parts: the research question, the disjoint-set data structure, the four variants (naive, rank only, compression only, and both), the three workloads, and the required deliverables.

2. Discussed pseudocode and algorithmic reasoning: how find walks parent pointers to the root, how path compression redirects each node on the path to the root, how union by rank chooses which root becomes the parent, and why find uses loops instead of recursion so a tall tree cannot overflow the stack.

3. Helped me design the experiments: the random, chain, and binomial-tree workloads, what to measure (parent-pointer traversals per find, tree height, and running time), and why the naive variant is skipped at large sizes.

4. Suggested test cases and edge cases, such as a single element, two elements, uniting elements that are already connected, out-of-range input, agreement across all four variants, and the height bound of floor(log2 n) with union by rank.

5. Helped check my understanding of the time complexity, including the bounds for each variant, the role of the inverse Ackermann function α(n), and why my results cannot distinguish α(n) from a constant.

6. Helped me interpret my results and organize the report, including the limitations section and ideas for future work