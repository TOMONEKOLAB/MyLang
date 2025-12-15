int g = 10;

g = g + 1;

{
    int g = 42;
    g = g + 1;

    {
        int g = 100;
        g = g + 1;
    }

    g = g + 10;
}

g = g + 10;

{
    int a = 2;

    {
        int b = a + 3;
        b = b + 1;

        {
            int a = 100;
            int c = a + b;
        }
    }

    g = a;
}

{
    int x = 5;
}
# x = 1; 

{
    int y = 1;
    # int y = 2;
}

{
    # int z = z + 1;
}
