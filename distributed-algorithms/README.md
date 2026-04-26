# Distributed algorithms track

This folder is a placeholder for the distributed-algorithms theory track of the umbrella repository. Coursework from the M1 QDCS *Distributed Algorithms* class will be cleaned up and added here once the corresponding TPs are ready for public release.

Topics that will be covered when the track is pushed:

- Self-stabilising algorithms, starting from Dijkstra's token-ring stabilisation and its successors.
- Leader election protocols (Chang-Roberts, Hirschberg-Sinclair) and their message-complexity analyses.
- Mutual exclusion (Lamport, Ricart-Agrawala, Maekawa).
- A short comparative discussion of synchronous versus asynchronous models, and where the impossibility results (FLP, in particular) actually bite.

The track is conceptual rather than performance-oriented: implementations are kept small, in C or Python, and the writeups focus on correctness arguments and message-complexity bounds rather than wall-clock benchmarks.
