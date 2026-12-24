// Checks for the semantic checker:  minic --ast examples/scopes.mc
// Each variable prints with its slot, e.g. x#0.

let x = 1;                 // x#0
{
    let x = 2;             // x#1: a new x that shadows the outer one
    print(x);              // x#1
    {
        let x = x + 10;    // x#2 = x#1 + 10: the right side sees the OUTER x
        print(x);          // x#2
    }
    print(x);              // x#1 again: x#2 is gone
}
print(x);                  // x#0 again

let i = 3;                 // i#3
while (i > 0) {
    let sq = i * i;        // sq#4: one slot, even though the loop runs 3 times
    print(sq);
    i = i - 1;             // assigns i#3, doesn't declare anything
}

if (x == 1) let y = 5;     // y#5: the if body is its own scope...
let y = 6;                 // y#6: ...so this is not a duplicate
