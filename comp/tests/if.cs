int print();
int a;

a = 0;
if (a) {
    a = 1;
}
print();

a = 1;
if (a) {
    a = 2;
}
print();

a = 5;
if (a > 3) {
    a = 10;
} else {
    a = 20;
}
print();

a = 2;
if (a > 3) {
    a = 10;
} else {
    a = 20;
}
print(a);

a = 5;
if (a > 0) {
    if (a > 3) {
        a = 100;
    }
}
print(a);
