// Checks for the parser:  minic --ast examples/parse.mc
print(2 + 3 * 4);          // (+ 2 (* 3 4))      * before +
print(1 - 2 - 3);          // (- (- 1 2) 3)      left-associative
print((1 + 2) * 3);        // (* (+ 1 2) 3)      brackets win
print(-2 * 3);             // (* (neg 2) 3)      unary minus binds tightest
print(1 + 2 < 3 == 1);     // (== (< (+ 1 2) 3) 1)

let x = 10;
while (x > 0) {
    if (x % 2 == 0) print(x); else { x = x - 1; }
    x = x - 1;
}

// Dangling else: the else belongs to the inner if
if (x == 0) if (x < 5) print(1); else print(2);
{ }
