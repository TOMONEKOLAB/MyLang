int print();
int a;

a = 0;

if (a) {
    a = 1;
}

if (a) {
    int b;
    b = 2;
    a = a + b;
} else {
    a = 3;
}

{
    if (a) {
        a = a + 1;
    }
}

print();
