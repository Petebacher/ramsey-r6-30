# R(6,28) ≥ 1290, R(6,29) ≥ 1300 and R(6,30) ≥ 1312

This repository gives a graph on 1289 vertices that contains no clique of 6 vertices and no independent set of 28 vertices.  It shows that the Ramsey number R(6,28) is at least 1290.  A published rule then gives R(6,29) ≥ 1300 and R(6,30) ≥ 1312.  Two separately written exact programs searched the graph and found no independent set of 28 vertices.  Three separately written exact programs found no independent set of 29, and the same three found none of 30.  (An unpublished draft of this release, 10 December 2026, claimed R(6,29) ≥ 1290 and R(6,30) ≥ 1300; the 28-set checks of 10 and 11 December raise both.)  The programs were written by AI sessions inside this project and the result has not been refereed (see "Limits").  Release version 1.0, 17 December 2026 (first public release).

## Result

| Bound | How | Baseline | Gain |
|---|---|---|---|
| **R(6,28) ≥ 1290** | the graph `Q1289.txt` has no K6 and no independent 28-set | 1190, derived from published values by the survey's rule 2.3.h; no source we could find prints a value | +100 |
| **R(6,29) ≥ 1300** | rule 2.3.h with p = 2: R(6,29) ≥ R(6,2) + R(6,28) + 6 − 2 = 6 + 1290 + 4 | 1211, derived the same way; no source we could find prints a value | +89 |
| **R(6,30) ≥ 1312** | rule 2.3.h with p = 3: R(6,3) + R(6,28) + 6 − 2 = 18 + 1290 + 4 | 1260, derived the same way; no source we could find prints a value | +52 |
| R(6,31) ≥ 1330 (consequence) | rule 2.3.h with p = 4: R(6,4) + R(6,28) + 4 = 36 + 1290 + 4 | 1282, derived the same way | +48 |
| R(6,32) ≥ 1353 (consequence) | rule 2.3.h with p = 5: R(6,5) + R(6,28) + 4 = 59 + 1290 + 4 | 1348, derived the same way, using R(6,11) ≥ 269 of AlexxRussell/ramsey-lower-bounds (8 December 2026); 1341 without it | +5 |

The graph is Q1289 = C(1289, 7, {0,2}), a cyclotomic Cayley graph on the integers modulo the prime 1289.  Two vertices x and y are joined when log_6(y − x) mod 7 is 0 or 2.  Here 6 is a primitive root mod 1289, and log_6 means the exponent k with 6^k ≡ y − x.  Because 1289 − 1 = 1288 = 7 · 184 and −1 = 6^644 with 644 ≡ 0 mod 7, the rule is symmetric, so the graph is undirected.  Every vertex has 368 neighbors.  Its clique number is exactly 5.  Its largest independent set has exactly 27 vertices: an independent 27-set exists (found by the positive controls), and two programs show there is no 28-set.

**One graph, two hashes.** `Q1289.txt` has 1289 lines of 1289 characters 0/1, with no header.  `Q1289.adj` is the same matrix with a first line `1289`; it is the input file of chk and clq, and its sha256 `b56b5bbfc976ae0dbc1f19e7f9e973b7c050b9e920df5f1f3bf3a4f90b4a78d9` is the hash recorded during the work.  `build.py` rebuilds both from the definition and compares them byte for byte.

**R(6,29) and R(6,30) directly.** Because the graph has no independent 28-set, it has none of 29 or 30 either.  Three programs checked those two sizes separately before the 28-set check.  Those direct checks give R(6,29) ≥ 1290 and R(6,30) ≥ 1290 by themselves.  Both are weaker than the bounds from rule 2.3.h, so they are kept here as cross-checks.

**Rule 2.3.h** (Radziszowski's survey *Small Ramsey Numbers*, DS1 revision 18, item 2.3.h): for 2 ≤ p ≤ q, R(k, p + q − 1) ≥ R(k, p) + R(k, q) + k − 3 (Xu and Xie; Xu, Xie and Radziszowski), with k − 2 in place of k − 3 for k ≥ 5 (Xu, Shao and Radziszowski, SIAM J. Discrete Math. 25 (2011)).  With k = 6 and q = 28 it gives R(6,29) ≥ 6 + 1290 + 4 = 1300 (p = 2, R(6,2) = 6) and R(6,30) ≥ 18 + 1290 + 4 = 1312 (p = 3, R(6,3) = 18).  For p = 2 this is the step R(k, q + 1) ≥ R(k, q) + 2k − 2 for k ≥ 5, Corollary 3 of the 2011 paper.  No graph on 1299 or 1311 vertices is shipped for these bounds; they rest on the rule and on R(6,28) ≥ 1290.

**Effect on other cells.** We recomputed every derivable lower bound R(k,l) for 3 ≤ k ≤ 45 and l ≤ 45 from the survey's values and rules, with and without R(6,28) ≥ 1290 (inputs as of 8 December 2026: the survey, Jang's repository, the jamesal1/ramsey_records table and our earlier releases; computed on 11 December 2026 with a closure script of the lab that is not part of this repository).  Five R(6,l) cells rise: the three in bold above and the two consequences R(6,31) ≥ 1330 and R(6,32) ≥ 1353.  On 17 December 2026 we recomputed the five baselines with every value published up to that day (Jang, jamesal1, AlexxRussell, ste-al, Galyavin, Beisel and the others listed under "Prior art"): R(6,28) 1190, R(6,29) 1211, R(6,30) 1260 and R(6,31) 1282 are unchanged, and R(6,32) rose from 1341 to 1348 because of AlexxRussell's R(6,11) ≥ 269.  No source we could find prints a value for R(6,26) to R(6,32).  The same run also raises R(28,28) from 51,738 to 51,838 through rule 2.3.h with R(28,6) and R(28,23).  We do not claim that cell: diagonal lower bounds for k = 28 from other constructions, which these inputs do not include, are probably far larger.  This run does not include values published only for l > 30 (for example Galyavin's Zenodo deposit, whose R(6,t) values start at t = 39).  The rules only build larger cells from smaller ones, so such values cannot change R(6,l) for l ≤ 32.

## Verification

Everything below was run on the files in this repository.  `SHA256SUMS` lists the hash of every file.

### How the search is split

The graph is a Cayley graph, so x → x + 1 is a symmetry and every vertex looks the same.  So if any independent set of size t exists, one exists that contains vertex 0.  Multiplication by a seventh power h (x → h x) fixes 0 and maps the graph onto itself, and the 184 seventh powers split the 920 non-neighbors of 0 into 5 orbits of 184 vertices, with representatives 2, 5, 7, 8 and 14.  So an independent t-set exists if and only if, for one of the five representatives c, the common non-neighbors of 0 and c (658 to 665 vertices) hold an independent (t − 2)-set.  Each program checks these five questions (fclq_fast uses an equivalent split; see below).  For t = 28 the five subgraphs must hold no independent 26-set.  For cliques: a K6 would put a K5 inside the 368 neighbors of 0.

### Three exact programs, no shared code

The 28-set, which carries the main result, was checked by two of the three programs: clq.c (21.0 hours on 11 threads, 10 to 11 December 2026; all 5 tasks NONE, need 26; 567.0 billion nodes; `logs/clq/Q1289_I28_o*.out`) and fclq_fast (all 5 orbit files: no clique of 26; 229.1 billion nodes, about 5.2 hours on 12 threads, 11 December 2026; `logs/fclq_fast_K26/`).  fclq_fast's orbits for this run were recomputed with nauty and are byte-identical to the files in `orbits/`.  chk.c was not run at this size.

| Program | Method | No independent 29-set | No independent 30-set |
|---|---|---|---|
| `checkers/chk/chk.c` with `runchk.sh` | Tomita-style color-bounded branch and bound; each of the 5 subgraphs is split again by its lowest vertex (658 to 665 tasks per subgraph) | all 5 subgraphs NONE at K = 27: 3,303 tasks, 0 found, 621.5 billion nodes, 7 to 8 December 2026, 14 processes | all 5 NONE at K = 28: 3,303 tasks, 0 found, 374.3 billion nodes, 27 to 29 November 2026, 14 processes |
| `checkers/fclq_fast/fclq_fast.c` | branch and bound on the complement with greedy color peeling; inputs are the five reduced orbit files in `orbits/` | all 5 files: no clique of 27; 133.3 billion nodes, about 5.3 hours on 8 threads | all 5 files: no clique of 28; 79.6 billion nodes, about 3.0 hours on 8 threads |
| `checkers/clq/clq.c` | bitset branch and bound with greedy coloring, OpenMP; one task per orbit representative | all 5 tasks NONE (need 27): 331.9 billion nodes, 13.1 hours on 11 threads, 9 to 10 December 2026 | all 5 tasks NONE (need 28): 200.2 billion nodes, 8.4 hours on 11 threads, 8 to 9 December 2026 |

Node totals are summed from the shipped logs.  The three were written separately (chk.c and fclq_fast.c in different AI working sessions, clq.c by a separate reviewing session) and share no code.  chk.c and clq.c use the same textbook method (color-bounded branch and bound), so they are separate code, not separate algorithms.

**fclq_fast's split.** fclq_fast works on G − N[0] (the 920 non-neighbors of 0), complemented, so an independent set of G is a clique there.  For each orbit root r in turn it searches the neighborhood of r minus the vertices of the orbits already cleared, for a clique of t − 2.  The five files in `orbits/` are those reduced graphs.  They were first written with the help of nauty, an outside program; `build.py` rebuilds all five from the definition with the Python standard library and finds them byte-identical, so nauty is not needed to trust them.

**No K6.** clq.c finds no 5-clique among the 368 neighbors of 0 (`logs/clq/Q1289_K6.out`), and the build script of the original work found the same by a separate exhaustive search in Python.  A K5 exists (control below), so the clique number is exactly 5.

### Positive controls (each program must find what does exist)

- chk.c: an independent 25-set in the subgraph for representative 14 (so an independent 27-set in G): 86 of 659 tasks FOUND (`logs/chk_control_K25/`).
- fclq_fast: a clique of 24 in `orbits/orbit000_root0.txt` (an independent 26-set in G through vertex 0), found and its witness verified in 1.7 seconds (`logs/fclq_fast_K28/control_clique24.out`).
- clq.c: an independent 25-set in the common non-neighbors of 0 and representative 2 (an independent 27-set in G), and a K4 among the neighbors of 0 (a K5 in G) (`logs/clq/Q1289_POSI27.out`, `logs/clq/Q1289_POSK5.out`).

### Every input traced to the definition

`build.py` (standard library only, under a second) checks every input each program read:

1. the graph rebuilt from the definition equals `Q1289.txt` and `Q1289.adj` byte for byte;
2. x → x + 1 and x → 223 x (223 = 6^7 mod 1289) are symmetries, and the 920 non-neighbors of 0 fall into exactly 5 orbits;
3. the five chk subgraph files rebuilt from the definition have the sha256 values that chk recorded in its own logs (`logs/chk_*/sub_1289_c*/LOG.txt`), for both sizes and the control;
4. the five fclq_fast orbit files rebuilt from the definition are byte-identical to `orbits/`;
5. each clq task in `logs/clq/*.task` is the right vertex set, and the five tasks for each size cover the five orbits once each.

We also checked that `build.py` fails when an orbit file or a task file is changed in one place.

### Reproduce

`bash reproduce.sh quick` checks the hashes, runs `build.py`, compiles the three programs and runs the controls, the K6 check and the two smallest orbit files at both sizes.  It takes about a minute.  `bash reproduce.sh` then reruns every exact search: about 1,200 CPU-hours in all on current desktop processors (clq about 42 hours on 11 threads, fclq_fast about 14 hours on 8 to 12 threads, chk.c about 44 hours on 14 processes).  It needs python3 and gcc with OpenMP.  `THREADS=N` sets the thread count (default 8).

## Prior art

As of 6 December 2026 (full search) and 10 December 2026 (recheck), no source we read prints any lower bound for R(6,26) to R(6,32), and none gives a (6,t)-graph on about 1289 vertices.

**Second recheck on the evening of 17 December 2026.**  A wider pass found nothing at R(6,26) to R(6,32), and one closely related work that must be credited:

- **T. Heo, "A new lower bound R(5,24) ≥ 565 from two-block cyclotomic graphs", Zenodo 10.5281/zenodo.25317446 (17 December 2026).**  Its Section 5 reports a scan of cyclotomic Cayley graphs Cay(Z_p, S), S a union of classes of index d ≤ 16, for the primes 250 ≤ p ≤ 1619, against every cell R(k,l) with 5 ≤ k ≤ 10.  That family and range contain our graph (p = 1289, d = 7).  The paper states that the graphs whose independence number could not be decided within its node limit all lie outside the survey table, among them "R(6,l) with l ≥ 28", and that it claims none of them.  So the family was scanned independently of us, and the exact decision for this graph, which is the work of this repository, is not in that paper.
- The Ramsey Graph Repository (ramseygraphs.org), pages for R(6,28) to R(6,32) read on 17 December 2026: no graph on file for any of them.
- C. J. Beisel's seven-copy rule R(a+1, 3b−2) ≥ 7R(a,b) − 6 (draft posted on the Ramsey Graph Repository, 29 November 2026) is the same inequality as Jang's rule D, which our baseline computation already applies; it gives R(6,28) ≥ 7·150 − 6 = 1044 and R(6,31) ≥ 7·183 − 6 = 1275, both below the baselines in the table.  Galyavin's rule R(k+1, 5s−4) ≥ 16R(k,s) − 15 (Zenodo 10.5281/zenodo.25129163) gives R(6,31) ≥ 16·80 − 15 = 1265, also below.
- Zenodo records with "Ramsey" in the title or description back to 25 November, GitHub repositories with "ramsey" in the name or description pushed since 27 November, and arXiv math.CO titles with "Ramsey" back to 2 December: nothing for these cells.  The five baselines were recomputed with every value found and did not change.

The paragraphs below are the earlier searches.

- The survey *Small Ramsey Numbers* (DS1 revision 18, April 2026) lists R(6,l) up to l = 22 (R(6,22) ≥ 1070).
- Rival tables read on 10 December 2026, after their latest commits that day: jamesal1/ramsey_records (760 files), daniel-munro/leaps-in-bounds (6,856 files; its R(6,l) pages stop at l = 15), fabiofurini/ramsey-number-lower-bounds (427 files), 8rulerstar/ramsey-lower-bounds, AlexxRussell/ramsey-lower-bounds, chrispbsmolen/ramsey-witnesses and NoamMarom1/ramsey-lower-bounds.  None has an R(6,26..32) entry or a 1289-vertex graph.  A recheck on 17 December 2026 found no change in Jang's repository (last commit 7 December) or in jamesal1's (last commit 10 December); AlexxRussell's repository gained R(24,24) ≥ 51,389 on 16 December, and ste-al/ramsey-zero (R(5,l), l ≥ 20, by five-copy constructions, 11 December) and Galyavin's Zenodo deposit 25129163 (R(5,t) for t ≥ 121 and R(6,t) for t = 51, 52 and 56 to 60 and above, 12 December) do not reach these cells.  The newest arXiv math.CO papers on Ramsey numbers (to 16 December) are asymptotic or upper-bound papers.  The DS1 survey page still shows revision 18 (24 April 2026).  A recheck on the night of 10 December (jamesal1 commit 5ea9f99, which added R(6,24) and R(6,25) witnesses, and four new repositories) found none either.  Google Research's ramsey_number_bounds folder, Jang's repository and the Quantavane repository have no R(6,l) entry above l = 22 (6 December).
- Zenodo: Galyavin's record 24694557 covers R(6,t) for t = 39 and up only; the 12 newest records with "Ramsey" in the title (to 8 December, read 10 December) have nothing for these cells.  arXiv: the newest 12 papers with "Ramsey" in the title (to 9 December) and searches on 6 December found nothing.
- Not covered: GitHub code search (needs a login), zbMATH Open, MathSciNet, Chinese-language journals, the full text of the 19 August 2026 arXiv paper on integer programming for circulant Ramsey numbers (title read only), and private work.  Nobody was contacted.

## Limits

- All three exact programs and `build.py` were written by AI sessions (Claude) inside this project.  No outside solver has been run on the graph, and the result has not been refereed.  A run of an outside solver would strengthen it.
- The prior-art search was limited (above).
- R(6,28) ≥ 1290, the main result, rests on two exact programs (clq.c and fclq_fast), not three.  chk.c, the third, was run only at 29 and 30.
- R(6,29) ≥ 1300 and R(6,30) ≥ 1312 depend on rule 2.3.h as stated in the survey.
- Not claimed: R(28,28) (see "Effect on other cells"), or cells beyond l = 32.

## Files

- `Q1289.txt`, `Q1289.adj`: the graph (without and with the header line).
- `build.py`: rebuilds the graph and every checker input from the definition.
- `checkers/chk/` (`chk.c`, `runchk.sh`), `checkers/fclq_fast/` (`fclq_fast.c`, `build.sh`), `checkers/clq/clq.c`: the three exact programs.
- `orbits/`: the five reduced orbit files searched by fclq_fast.
- `reproduce.sh`: runs everything.
- `logs/`: the original outputs.  `chk_K27`, `chk_K28` and `chk_control_K25` hold chk's LOG and SUMMARY per subgraph, plus `nodes.txt`, the node total summed from the per-task files (not shipped; 3,303 per size).  `fclq_fast_K26`, `fclq_fast_K27` and `fclq_fast_K28` hold the per-orbit outputs and controls.  `clq` holds every task file and output, including the 28-set run `Q1289_I28_o*`, and `manifest_Q1289.json`, the task list of the first clq batch (sizes of the K6, 30-set and control tasks; entries for two other graphs that ran in the same batch were removed).  The clq output `Q1289_I29_o0.out` was written during the work under the task name `Q1289_POSI29`; it is the real search for an independent 29-set through 0 and representative 2, not a control, and it is renamed here.  In some logs a folder path was removed from file names; nothing else was changed.

## Changelog

- **v1.0 (17 December 2026).**  First public release.  R(6,28) ≥ 1290 (28-set checks of 10 and 11 December), which raises R(6,29) to 1300 and R(6,30) to 1312 by rule 2.3.h; baselines and prior-art search refreshed on 17 December 2026 (R(6,32) baseline 1348).  Earlier drafts (10 December 2026: R(6,29) ≥ 1290 and R(6,30) ≥ 1300) were never made public.  `reproduce.sh quick` was rerun on 17 December 2026 and passes.

## License and citation

Code (`build.py`, `chk.c`, `runchk.sh`, `fclq_fast.c`, `build.sh`, `clq.c`, `reproduce.sh`) is under the MIT License; the graph, the orbit files, the logs and this README are under CC BY 4.0 (see `LICENSE`).  Please cite this repository (`CITATION.cff`).

This work was directed by Peter J. Chrisbacher.  The search, the checks and this write-up were carried out with AI coding agents (Anthropic's Claude Code), working under fixed rules: every claim needs independently written exact checks with positive controls and a check of published results before any announcement.  A separate AI review session rebuilt the graph independently and checked the split, the controls and the claim (7 December 2026).

## Glossary

- **Ramsey number R(k, l):** the smallest n such that every graph on n vertices has a clique of k vertices or an independent set of l vertices.  A graph on n vertices with neither shows R(k, l) ≥ n + 1.
- **Clique, K_k:** a set of k vertices that are pairwise joined.  **Independent set:** a set of vertices with no edge among them.
- **Cayley graph, cyclotomic graph:** a graph on the integers mod p where joining depends only on the difference; cyclotomic means the allowed differences are unions of classes of powers of a primitive root.
- **Primitive root:** a number whose powers run through every nonzero residue mod p.
- **Orbit:** a group of vertices that the graph's symmetries move into one another; checking one representative covers the whole group.
- **N(0), N[0]:** the neighbors of vertex 0; N[0] also includes 0.
- **Positive control:** a run that must answer "yes", showing the program can find what it looks for.
- **Search nodes:** the number of partial sets a program examined.
- **DS1:** Radziszowski's dynamic survey *Small Ramsey Numbers*, Electronic Journal of Combinatorics.
