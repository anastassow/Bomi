int multiply(int x, int y) { return x * y; }
int substract(int x, int y) { return x - y; }
int addition(int x, int y) { return x + y; }

int main() {

    int x = 4;
    int y = 2;
    int z = substract(x, y) + addition(x, y);

    if (z != 8) return 1;                      /* substract + addition */
    if (multiply(x, y) + z != 16) return 2;    /* multiply + z         */

    return 0;
}