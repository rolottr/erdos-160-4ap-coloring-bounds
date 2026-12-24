#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

// Independent C++17 bitmask verifier for Erdos Problem #160 witnesses.

static bool verify_file(const string& path, int& out_n, int& out_k, long long& out_aps) {
    ifstream fin(path);
    if (!fin) { cerr << "Cannot open " << path << "\n"; return false; }
    int N, K;
    if (!(fin >> N >> K)) { cerr << "Bad header in " << path << "\n"; return false; }
    vector<int> col(N);
    for (int i = 0; i < N; ++i) {
        if (!(fin >> col[i]) || col[i] < 0 || col[i] >= K) {
            cerr << "Bad color at " << i << " in " << path << "\n";
            return false;
        }
    }
    long long aps = 0;
    for (int d = 1; 3 * d < N; ++d) {
        for (int a = 0; a + 3 * d < N; ++a) {
            aps++;
            unsigned mask = (1u << col[a]) | (1u << col[a + d]) |
                            (1u << col[a + 2 * d]) | (1u << col[a + 3 * d]);
            if (__builtin_popcount(mask) < 3) {
                cerr << "VIOLATION in " << path << ": 4-AP ("
                     << (a + 1) << "," << (a + d + 1) << ","
                     << (a + 2 * d + 1) << "," << (a + 3 * d + 1) << ")\n";
                return false;
            }
        }
    }
    // Negative control: verify mutating 1 position breaks at least one 4-AP
    bool caught = false;
    for (int pos = 0; pos < N && !caught; ++pos) {
        int orig = col[pos];
        for (int nc = 0; nc < K && !caught; ++nc) {
            if (nc == orig) continue;
            col[pos] = nc;
            for (int d = 1; 3 * d < N && !caught; ++d) {
                for (int a = 0; a + 3 * d < N; ++a) {
                    unsigned mask = (1u << col[a]) | (1u << col[a + d]) |
                                    (1u << col[a + 2 * d]) | (1u << col[a + 3 * d]);
                    if (__builtin_popcount(mask) < 3) { caught = true; break; }
                }
            }
            col[pos] = orig;
        }
    }
    if (!caught) { cerr << "Negative control failed on " << path << "\n"; return false; }
    out_n = N; out_k = K; out_aps = aps;
    return true;
}

int main() {
    vector<string> files = {
        "data/CWIN_K3_N12.txt",
        "data/CWIN_K4_N22.txt",
        "data/CWIN_K5_N35.txt",
        "data/FWIN_K7_N71.txt",
        "data/CWIN_K8_N98.txt",
        "data/CWIN_K9_N123.txt",
        "data/CWIN_K10_N154.txt",
        "data/CWIN_K11_N186.txt",
        "data/CWIN_K12_N224.txt"
    };
    for (const auto& f : files) {
        int n = 0, k = 0; long long aps = 0;
        if (!verify_file(f, n, k, aps)) return 1;
        cout << "[CPP OK] " << f << ": k=" << k << ", N=" << n
             << " (" << aps << " 4-APs verified, 0 bad, neg-ctrl PASS)\n";
    }
    cout << "CPP INDEPENDENT VERIFICATION PASSED.\n";
    return 0;
}
