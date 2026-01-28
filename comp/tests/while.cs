int print();
int i;

i = 0;
while (i < 5) {
    print();
    i = i + 1;
}

i = 0;
while (i < 10) {
    i = i + 1;
    if (i > 5) {
        i = 10;
    }
}
print(i);

i = 10;
while (i < 5) {
    i = i + 1;
}
print(i);
