int x;
int y = 10;

x = 0;

{
    int a;
    a = 5;
    {
        int b = 2;
        b = a + 1;
    }
    x = a;
}

{
    # empty block
}
