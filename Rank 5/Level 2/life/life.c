#include "life.h"

int main(int ac, char **av)
{
	if (ac != 4)
		return (1);

	int w = atoi(av[1]), h = atoi(av[2]), iters = atoi(av[3]);
	char *b = malloc(w * h), *t = malloc(w * h), c, *swap;
	int x = 0, y = 0, draw = 0, n, i, j, nx, ny;

	if (!b || !t)
		return (1);

	for (i = 0; i < w * h; i++)
		b[i] = ' ';

	while (read(0, &c, 1) > 0)
	{
		if (c == 'w' && y > 0) y--;
		else if (c == 's' && y < h - 1) y++;
		else if (c == 'a' && x > 0) x--;
		else if (c == 'd' && x < w - 1) x++;
		else if (c == 'x') draw = !draw;
		else continue;

		if (draw)
			b[y * w + x] = 'O';
	}

	while (iters--)
	{
		for (y = 0; y < h; y++)
		{
			for (x = 0; x < w; x++)
			{
				n = 0;
				for (i = -1; i <= 1; i++)
				{
					for (j = -1; j <= 1; j++)
					{
						if (i == 0 && j == 0) continue;
						nx = x + j;
						ny = y + i;
						if (nx >= 0 && nx < w && ny >= 0 && ny < h && b[ny * w + nx] == 'O')
							n++;
					}
				}
				if (b[y * w + x] == 'O')
					t[y * w + x] = (n == 2 || n == 3) ? 'O' : ' ';
				else
					t[y * w + x] = (n == 3) ? 'O' : ' ';
			}
		}
		swap = b;
		b = t;
		t = swap;
	}

	for (i = 0; i < w * h; i++)
	{
		putchar(b[i]);
		if ((i + 1) % w == 0)
			putchar('\n');
	}

	free(b);
	free(t);
	return (0);
}