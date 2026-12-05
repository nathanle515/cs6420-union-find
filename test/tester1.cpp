#include <catch2/catch_all.hpp>
#include <random>

#define UNIT_TEST
#include "../src/part1.cpp"
#undef UNIT_TEST

using namespace std;

// Builds the chain 0 -> 1 -> 2 -> ... -> n-1 (naive linking only).
void build_chain(DisjointSet &ds, int n)
{
    for (int i = 0; i + 1 < n; i++)
    {
        ds.unite(i, i + 1);
    }
}

TEST_CASE("Every element starts in its own set")
{
    for (int v = 0; v < VARIANT_COUNT; v++)
    {
        DisjointSet ds(5, USE_RANK[v], USE_COMPRESSION[v]);

        CHECK(ds.count == 5);

        for (int i = 0; i < 5; i++)
        {
            CHECK(ds.find(i) == i);
        }
    }
}

TEST_CASE("Union connects two elements")
{
    for (int v = 0; v < VARIANT_COUNT; v++)
    {
        DisjointSet ds(6, USE_RANK[v], USE_COMPRESSION[v]);

        CHECK_FALSE(ds.connected(1, 4));
        CHECK(ds.unite(1, 4));
        CHECK(ds.connected(1, 4));
        CHECK_FALSE(ds.connected(1, 2));
        CHECK(ds.count == 5);
    }
}

TEST_CASE("Union of elements already connected does nothing")
{
    for (int v = 0; v < VARIANT_COUNT; v++)
    {
        DisjointSet ds(4, USE_RANK[v], USE_COMPRESSION[v]);

        ds.unite(0, 1);

        CHECK_FALSE(ds.unite(0, 1));
        CHECK_FALSE(ds.unite(1, 0));
        CHECK_FALSE(ds.unite(2, 2));
        CHECK(ds.count == 3);
    }
}

TEST_CASE("Connectivity is transitive")
{
    for (int v = 0; v < VARIANT_COUNT; v++)
    {
        DisjointSet ds(6, USE_RANK[v], USE_COMPRESSION[v]);

        ds.unite(0, 1);
        ds.unite(2, 3);
        ds.unite(1, 2);

        CHECK(ds.connected(0, 3));
        CHECK(ds.connected(3, 0));
        CHECK_FALSE(ds.connected(0, 4));
        CHECK(ds.count == 3);
    }
}

TEST_CASE("All four variants agree on random input")
{
    int n = 300;
    vector<DisjointSet> sets;

    for (int v = 0; v < VARIANT_COUNT; v++)
    {
        sets.push_back(DisjointSet(n, USE_RANK[v], USE_COMPRESSION[v]));
    }

    mt19937 gen(1234);
    uniform_int_distribution<int> pick(0, n - 1);

    for (int step = 0; step < 400; step++)
    {
        int a = pick(gen);
        int b = pick(gen);

        for (int v = 0; v < VARIANT_COUNT; v++)
        {
            sets[v].unite(a, b);
        }
    }

    // Every pair must be connected in all variants or in none of them.
    for (int i = 0; i < 2000; i++)
    {
        int a = pick(gen);
        int b = pick(gen);
        bool expected = sets[0].connected(a, b);

        for (int v = 1; v < VARIANT_COUNT; v++)
        {
            REQUIRE(sets[v].connected(a, b) == expected);
        }
    }

    for (int v = 1; v < VARIANT_COUNT; v++)
    {
        CHECK(sets[v].count == sets[0].count);
    }
}

TEST_CASE("Naive linking builds a chain")
{
    DisjointSet ds(100, false, false);

    build_chain(ds, 100);

    CHECK(ds.height() == 99);
}

TEST_CASE("Union by rank keeps the tree short")
{
    // Height must never go above floor(log2(n)).
    int sizes[] = {2, 3, 8, 100, 1000, 1024};

    for (int i = 0; i < 6; i++)
    {
        int n = sizes[i];
        DisjointSet chain(n, true, false);
        DisjointSet random(n, true, false);

        build_chain(chain, n);

        mt19937 gen(99);
        uniform_int_distribution<int> pick(0, n - 1);

        for (int k = 0; k < 3 * n; k++)
        {
            int a = pick(gen);
            int b = pick(gen);
            random.unite(a, b);
        }

        int limit = (int)floor(log2(n));

        CHECK(chain.height() <= limit);
        CHECK(random.height() <= limit);
    }
}

TEST_CASE("Path compression flattens the path")
{
    DisjointSet ds(50, false, true);

    build_chain(ds, 50);

    CHECK(ds.height() == 49);

    int root = ds.find(0);

    // Every node on the old path now points straight at the root.
    for (int i = 0; i < 49; i++)
    {
        CHECK(ds.parent[i] == root);
    }

    CHECK(ds.height() == 1);
}

TEST_CASE("Traversals are counted")
{
    DisjointSet naive(10, false, false);
    DisjointSet compress(10, false, true);

    build_chain(naive, 10);
    build_chain(compress, 10);

    naive.traversals = 0;
    compress.traversals = 0;

    // find(0) walks 9 pointers up the chain.
    naive.find(0);
    CHECK(naive.traversals == 9);
    naive.find(0);
    CHECK(naive.traversals == 18);

    // With compression the second find only needs 1 pointer.
    compress.find(0);
    CHECK(compress.traversals == 17);  // 9 up the chain + 8 while flattening
    compress.traversals = 0;
    compress.find(0);
    CHECK(compress.traversals == 1);
}

TEST_CASE("Single element")
{
    for (int v = 0; v < VARIANT_COUNT; v++)
    {
        DisjointSet ds(1, USE_RANK[v], USE_COMPRESSION[v]);

        cout << NAMES[v] << ": n = 1, find(0) = " << ds.find(0) << endl;

        CHECK(ds.find(0) == 0);
        CHECK(ds.connected(0, 0));
        CHECK_FALSE(ds.unite(0, 0));
        CHECK(ds.count == 1);
        CHECK(ds.height() == 0);
    }
}

TEST_CASE("Two elements")
{
    for (int v = 0; v < VARIANT_COUNT; v++)
    {
        DisjointSet ds(2, USE_RANK[v], USE_COMPRESSION[v]);

        CHECK(ds.unite(0, 1));
        CHECK(ds.connected(0, 1));
        CHECK(ds.count == 1);
        CHECK(ds.height() == 1);
    }
}

TEST_CASE("Elements out of range throw")
{
    DisjointSet ds(5, true, true);

    CHECK_THROWS_AS(ds.find(-1), out_of_range);
    CHECK_THROWS_AS(ds.find(5), out_of_range);
    CHECK_THROWS_AS(ds.unite(0, 7), out_of_range);
}

TEST_CASE("Inverse Ackermann values")
{
    CHECK(inverse_ackermann(1) == 0);
    CHECK(inverse_ackermann(2) == 0);
    CHECK(inverse_ackermann(3) == 1);
    CHECK(inverse_ackermann(4) == 2);
    CHECK(inverse_ackermann(7) == 2);
    CHECK(inverse_ackermann(8) == 3);
    CHECK(inverse_ackermann(2047) == 3);
    CHECK(inverse_ackermann(2048) == 4);
    CHECK(inverse_ackermann(1000000000) == 4);
}
