#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <random>
#include <cmath>
#include <stdexcept>
#include "alg_stopwatch.h"

using namespace std;

// The four variants. Each one is a different combination of the two
// optimizations, so a single class can handle all of them.
const int VARIANT_COUNT = 4;
const string NAMES[VARIANT_COUNT] = {"naive", "rank only", "compression only", "rank + compression"};
const bool USE_RANK[VARIANT_COUNT] = {false, true, false, true};
const bool USE_COMPRESSION[VARIANT_COUNT] = {false, false, true, true};

// Disjoint-set union (Union-Find) stored as a forest of parent pointers.
class DisjointSet
{
public:
    vector<int> parent;
    vector<int> ranks;
    bool use_rank;
    bool use_compression;
    int count;             // number of separate sets
    long long traversals;  // parent pointers followed so far
    long long finds;       // number of calls to find

    DisjointSet(int n, bool rank_on, bool compression_on)
    {
        use_rank = rank_on;
        use_compression = compression_on;
        count = n;
        traversals = 0;
        finds = 0;

        for (int i = 0; i < n; i++)
        {
            parent.push_back(i);
            ranks.push_back(0);
        }
    }

    // Returns the root of x. Done with loops (not recursion) so a very
    // tall tree cannot overflow the stack.
    int find(int x)
    {
        if (x < 0 || x >= (int)parent.size())
        {
            throw out_of_range("element is out of range");
        }

        finds++;

        // First pass: walk up to the root.
        int root = x;

        while (parent[root] != root)
        {
            root = parent[root];
            traversals++;
        }

        // Second pass: point every node on the path straight at the root.
        if (use_compression)
        {
            while (parent[x] != root)
            {
                int next = parent[x];
                parent[x] = root;
                x = next;
                traversals++;
            }
        }

        return root;
    }

    // Joins the sets of a and b. Returns false if they were already joined.
    bool unite(int a, int b)
    {
        int root_a = find(a);
        int root_b = find(b);

        if (root_a == root_b)
        {
            return false;
        }

        if (use_rank)
        {
            // Hang the shorter tree under the taller one.
            if (ranks[root_a] < ranks[root_b])
            {
                parent[root_a] = root_b;
            }
            else if (ranks[root_a] > ranks[root_b])
            {
                parent[root_b] = root_a;
            }
            else
            {
                parent[root_b] = root_a;
                ranks[root_a]++;
            }
        }
        else
        {
            // Naive: always hang a's tree under b's tree.
            parent[root_a] = root_b;
        }

        count--;

        return true;
    }

    bool connected(int a, int b)
    {
        return find(a) == find(b);
    }

    // Height of the tallest tree (a single node has height 0).
    // Uses a depth table so the whole forest is checked in O(n).
    int height()
    {
        int n = parent.size();
        vector<int> depth(n, -1);
        vector<int> path;
        int tallest = 0;

        for (int i = 0; i < n; i++)
        {
            path.clear();
            int current = i;

            // Climb until we reach a node whose depth is already known.
            while (depth[current] == -1 && parent[current] != current)
            {
                path.push_back(current);
                current = parent[current];
            }

            if (depth[current] == -1)
            {
                depth[current] = 0;  // it is a root
            }

            // Fill in the depths on the way back down.
            int d = depth[current];

            for (int j = path.size() - 1; j >= 0; j--)
            {
                d++;
                depth[path[j]] = d;
            }

            if (depth[i] > tallest)
            {
                tallest = depth[i];
            }
        }

        return tallest;
    }
};

// Inverse Ackermann function alpha(n), using the CLRS definition.
// It is never larger than 4 for any n that fits in a computer.
int inverse_ackermann(int n)
{
    if (n <= 2)
    {
        return 0;
    }
    if (n == 3)
    {
        return 1;
    }
    if (n <= 7)
    {
        return 2;
    }
    if (n <= 2047)
    {
        return 3;
    }

    return 4;
}

// WORKLOAD 1: n random unions, then n random finds.
// Returns the tree height right after the unions.
int random_workload(DisjointSet &ds, int n)
{
    mt19937 gen(6420);  // same seed, so every variant sees the same operations
    uniform_int_distribution<int> pick(0, n - 1);

    for (int i = 0; i < n; i++)
    {
        int a = pick(gen);
        int b = pick(gen);
        ds.unite(a, b);
    }

    int height = ds.height();

    for (int i = 0; i < n; i++)
    {
        ds.find(pick(gen));
    }

    return height;
}

// WORKLOAD 2 (bad for naive): unite(0,1), unite(1,2), ... builds one long
// chain when the linking is naive. Then find(0) is called n times.
int chain_workload(DisjointSet &ds, int n)
{
    for (int i = 0; i + 1 < n; i++)
    {
        ds.unite(i, i + 1);
    }

    int height = ds.height();

    for (int i = 0; i < n; i++)
    {
        ds.find(0);
    }

    return height;
}

// WORKLOAD 3 (bad for rank only): joins trees of equal size again and again,
// which builds a binomial tree of height log2(n). Then every element is
// found once. n must be a power of 2.
int binomial_workload(DisjointSet &ds, int n)
{
    for (int step = 1; step < n; step = step * 2)
    {
        for (int i = 0; i + step < n; i = i + 2 * step)
        {
            ds.unite(i, i + step);
        }
    }

    int height = ds.height();

    for (int i = 0; i < n; i++)
    {
        ds.find(i);
    }

    return height;
}

// Runs one workload on all four variants for each size and prints a table.
// The naive variant builds very tall trees on some inputs, so it is skipped
// for sizes above naive_limit to keep the running time reasonable.
void run_experiment(const string &title, const vector<int> &sizes, int naive_limit, int (*workload)(DisjointSet &, int))
{
    cout << "==== " << title << " ====" << endl;

    for (int s = 0; s < (int)sizes.size(); s++)
    {
        int n = sizes[s];

        cout << endl;
        cout << "n = " << n << "   alpha(n) = " << inverse_ackermann(n)
             << "   log2(n) = " << fixed << setprecision(1) << log2(n) << endl;
        cout << left << setw(20) << "variant" << right << setw(18) << "traversals/find"
             << setw(14) << "tree height" << setw(14) << "time (ms)" << endl;

        for (int v = 0; v < VARIANT_COUNT; v++)
        {
            if (v == 0 && n > naive_limit)
            {
                cout << left << setw(20) << NAMES[v] << "skipped (too slow)" << endl;
                continue;
            }

            DisjointSet ds(n, USE_RANK[v], USE_COMPRESSION[v]);

            StopWatch watch;
            int height = workload(ds, n);
            double ms = watch.elapsed_time() / 1000000.0;

            double per_find = (double)ds.traversals / ds.finds;

            cout << left << setw(20) << NAMES[v] << right << setw(18) << setprecision(3) << per_find
                 << setw(14) << height << setw(14) << setprecision(2) << ms << endl;
        }
    }

    cout << endl;
}

#ifndef UNIT_TEST

int main()
{
    cout << "Union-Find experiment" << endl;
    cout << "tree height = height right after the union phase" << endl;
    cout << "traversals/find = parent pointers followed per call to find (whole run)" << endl;
    cout << endl;

    run_experiment("Random unions and finds", {1000, 10000, 100000, 1000000}, 100000, random_workload);
    run_experiment("Chain (bad case for naive)", {1000, 2000, 4000, 8000, 16000}, 16000, chain_workload);
    run_experiment("Binomial tree (bad case for rank only)", {1024, 16384, 262144, 1048576}, 1048576, binomial_workload);

    return 0;
}

#endif
