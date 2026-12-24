// Prints every prime below 30:  make run SRC=examples/primes.mc
let n = 2;
while (n < 30) {
    let d = 2;
    let prime = 1;
    while (d * d <= n) {
        if (n % d == 0) prime = 0;
        d = d + 1;
    }
    if (prime == 1) print(n);
    n = n + 1;
}
