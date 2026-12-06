int count(int n) {
    if (n == 0) return 0;
    count(n - 1);
}

int main() {
    count(3);  // count down from 3
}