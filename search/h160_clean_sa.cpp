#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
using namespace std;

// Pure exact-cost Focused-SA with deep cooling (T: 0.55 -> 0.05) + 2-swaps for Erdos #160!
struct AP4 { int p[4]; };

int K;
vector<AP4> aps;
vector<vector<int>> inc;
vector<int> col;
vector<array<uint8_t, 16>> ap_cnt;
vector<uint8_t> ap_dist;

inline int pen(uint8_t d) { return (d >= 3) ? 0 : (d == 2 ? 1 : 3); }

bool verify_full(int N, const vector<int>& c) {
    for (int d = 1; 3 * d < N; ++d)
        for (int a = 0; a + 3 * d < N; ++a) {
            int m = (1 << c[a]) | (1 << c[a+d]) | (1 << c[a+2*d]) | (1 << c[a+3*d]);
            if (__builtin_popcount(m) < 3) return false;
        }
    return true;
}

bool solve_clean(int N, double max_sec, mt19937_64& rng, vector<int>& warm) {
    aps.clear();
    inc.assign(N, {});
    for (int d = 1; 3 * d < N; ++d) {
        for (int a = 0; a + 3 * d < N; ++a) {
            int id = aps.size();
            aps.push_back({{a, a + d, a + 2 * d, a + 3 * d}});
            for (int j = 0; j < 4; ++j) inc[a + j * d].push_back(id);
        }
    }
    int M = aps.size();
    col.assign(N, 0);
    ap_cnt.assign(M, {});
    ap_dist.assign(M, 0);

    auto t0 = chrono::steady_clock::now();
    int global_best = 1e9, restarts = 0;

    while (chrono::duration<double>(chrono::steady_clock::now() - t0).count() < max_sec) {
        restarts++;
        bool use_warm = (!warm.empty() && (restarts % 3 != 0));
        if (use_warm) {
            int wn = min((int)warm.size(), N);
            if (restarts & 1) {
                for (int i = 0; i < wn; ++i) col[i] = warm[i];
                for (int i = wn; i < N; ++i) col[i] = rng() % K;
            } else {
                int sh = N - wn;
                for (int i = 0; i < sh; ++i) col[i] = rng() % K;
                for (int i = 0; i < wn; ++i) col[sh + i] = warm[i];
            }
            if (restarts > 2) {
                int pert = 2 + (rng() % max(4, N / 6));
                for (int p = 0; p < pert; ++p) col[rng() % N] = rng() % K;
            }
        } else {
            for (int i = 0; i < N; ++i) col[i] = rng() % K;
        }

        vector<int> bad_list;
        vector<int> bad_pos(M, -1);
        int cur_cost = 0;
        for (int id = 0; id < M; ++id) {
            ap_cnt[id].fill(0);
            uint8_t d = 0;
            for (int j = 0; j < 4; ++j) if (ap_cnt[id][col[aps[id].p[j]]]++ == 0) d++;
            ap_dist[id] = d;
            cur_cost += pen(d);
            if (d <= 2) { bad_pos[id] = bad_list.size(); bad_list.push_back(id); }
        }
        if (cur_cost < global_best) global_best = cur_cost;
        if (cur_cost == 0 && verify_full(N, col)) { warm = col; return true; }

        double T0 = use_warm ? 0.50 : 0.80;
        double T1 = 0.055;
        int steps = (N <= 105) ? 5000000 : 3500000;
        double ratio = pow(T1 / T0, 1.0 / (steps / 512));
        double T = T0, invT = 1.0 / T;

        for (int st = 0; st < steps; ++st) {
            if ((st & 511) == 0) {
                T *= ratio; invT = 1.0 / T;
                if ((st & 16383) == 0 && chrono::duration<double>(chrono::steady_clock::now() - t0).count() >= max_sec) break;
            }
            // Focused selection: 55% violated AP4 vertex, 45% uniform random!
            int v;
            if (!bad_list.empty() && (rng() % 100) < 55) {
                int pid = bad_list[rng() % bad_list.size()];
                v = aps[pid].p[rng() & 3];
            } else {
                v = rng() % N;
            }
            int oc = col[v];
            int nc = (oc + 1 + rng() % (K - 1)) % K;
            int delta = 0;
            for (int id : inc[v]) {
                uint8_t d0 = ap_dist[id];
                uint8_t d1 = d0 - (ap_cnt[id][oc] == 1) + (ap_cnt[id][nc] == 0);
                if (d1 != d0) delta += pen(d1) - pen(d0);
            }
            if (delta <= 0 || ((double)(rng() >> 11) * (1.0 / (1ULL << 53))) < exp(-delta * invT)) {
                col[v] = nc;
                cur_cost += delta;
                for (int id : inc[v]) {
                    bool b0 = (ap_dist[id] <= 2);
                    if (--ap_cnt[id][oc] == 0) ap_dist[id]--;
                    if (ap_cnt[id][nc]++ == 0) ap_dist[id]++;
                    bool b1 = (ap_dist[id] <= 2);
                    if (b0 && !b1) {
                        int p = bad_pos[id];
                        int last = bad_list.back();
                        bad_list[p] = last; bad_pos[last] = p;
                        bad_list.pop_back(); bad_pos[id] = -1;
                    } else if (!b0 && b1) {
                        bad_pos[id] = bad_list.size();
                        bad_list.push_back(id);
                    }
                }
                if (cur_cost < global_best) {
                    global_best = cur_cost;
                    if (cur_cost == 0 && verify_full(N, col)) { warm = col; return true; }
                }
            }
        }
    }
    cerr << "  [CLEAN FAIL K=" << K << " N=" << N << " restarts=" << restarts << " best=" << global_best << "]\n";
    return false;
}

int main(int argc, char** argv) {
    K = atoi(argv[1]);
    int N_start = atoi(argv[2]);
    int N_max = atoi(argv[3]);
    double sec_per_N = atof(argv[4]);
    string out_dir = argv[5];
    uint64_t seed = stoull(argv[6]);
    string warm_file = (argc >= 8) ? argv[7] : "";
    mt19937_64 rng(seed);

    vector<int> warm;
    if (!warm_file.empty()) {
        ifstream fin(warm_file);
        int wn, wk;
        if (fin >> wn >> wk) {
            warm.resize(wn);
            for (int i = 0; i < wn; ++i) fin >> warm[i];
        }
    }
    for (int N = N_start; N <= N_max; ++N) {
        auto t0 = chrono::steady_clock::now();
        bool ok = solve_clean(N, sec_per_N, rng, warm);
        double dt = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
        if (ok) {
            cerr << "🔥🔥🔥 [CLEAN K=" << K << "] PROVED h(" << N << ") <= " << K << " (" << dt << "s) 🔥🔥🔥\n";
            ofstream fout(out_dir + "/CWIN_K" + to_string(K) + "_N" + to_string(N) + ".txt");
            fout << N << " " << K << "\n";
            for (int i = 0; i < N; ++i) fout << warm[i] << (i + 1 == N ? "\n" : " ");
        } else {
            break;
        }
    }
    return 0;
}
