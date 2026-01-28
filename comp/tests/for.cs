int print();
int sum;

sum = 0;
for (int i = 0; i < 5; i = i + 1) {
    sum = sum + i;
    print(sum);
}

sum = 0;
for (int i = 0; i < 10; i = i + 1) {
    if (i > 5) {
        sum = sum + i;
    }
}
print(sum);

sum = 0;
for (int i = 0; i < 5; i = i + 1) {
    sum = sum + i;
}
print(sum);
