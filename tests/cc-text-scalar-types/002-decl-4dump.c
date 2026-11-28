struct ssss {
    double b, d, c[5];
    long *const *restrict a;
    int v[4][2];
} foo(int, char *[], short[]);

struct ssss {
    double b;
    double d, c[5];
    long *const *restrict a;
    int v[4][2];
};

struct { int x, y; } const * volatile *restrict bar;
