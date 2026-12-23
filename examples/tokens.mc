// Every kind of token, for checking the lexer with:  minic --tokens examples/tokens.mc
let x = 10;
let total_2 = x * 3 + 4 / 2 - 1 % 5;
if (x == 10) { print(x); } else { print(0); }
while (x != 0) { x = x - 1; }
print(x <= 3);  print(x >= 3);  print(x < 3);  print(x > 3);
let letter = 1; // "letter" is a name, not the keyword "let"
print(2147483647);
