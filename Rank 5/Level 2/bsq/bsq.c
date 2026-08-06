#include "bsq.h"

void solve(FILE *f)
{
	int r = 0, c = -1, max = 0, mr = 0, mc = 0, err = 0, cur_c;
	char e, o, fl, extra;
	
	if (fscanf(f, "%d %c %c %c\n", &r, &e, &o, &fl) != 4 || e == o || e == fl || o == fl || r < 1)
	{
		fprintf(stderr, "map error\n");
		return;
	}

	char **map = calloc(r, sizeof(char *));
	size_t len = 0;
	int *dp = NULL, *next = NULL;

	for (int i = 0; i < r; i++)
	{
		len = 0;
		if (getline(&map[i], &len, f) == -1) { err = 1; break; }
		
		cur_c = 0;
		while (map[i][cur_c] && map[i][cur_c] != '\n') cur_c++;
		if (map[i][cur_c] != '\n') { err = 1; break; }
		map[i][cur_c] = '\0';

		if (c == -1)
		{
			c = cur_c;
			if (c < 1) { err = 1; break; }
			dp = calloc(c, sizeof(int));
			next = calloc(c, sizeof(int));
		}
		if (c != cur_c) { err = 1; break; }

		for (int j = 0; j < c; j++)
		{
			if (map[i][j] != e && map[i][j] != o) { err = 1; break; }
			
			if (map[i][j] == e)
			{
				if (i == 0 || j == 0) next[j] = 1;
				else
				{
					int min = dp[j];
					if (dp[j-1] < min) min = dp[j-1];
					if (next[j-1] < min) min = next[j-1];
					next[j] = min + 1;
				}
				if (next[j] > max)
				{
					max = next[j];
					mr = i;
					mc = j;
				}
			}
			else next[j] = 0;
		}
		int *tmp = dp; dp = next; next = tmp;
	}

	if (!err && fscanf(f, "%c", &extra) == 1) err = 1;

	if (err)
		fprintf(stderr, "map error\n");
	else
	{
		for (int i = mr - max + 1; i <= mr; i++)
			for (int j = mc - max + 1; j <= mc; j++)
				map[i][j] = fl;
				
		for (int i = 0; i < r; i++)
			fprintf(stdout, "%s\n", map[i]);
	}

	for (int i = 0; i < r; i++)
		if (map[i]) free(map[i]);
	free(map);
	if (dp) free(dp);
	if (next) free(next);
}

int main(int ac, char **av)
{
	if (ac == 1)
		solve(stdin);
	else
	{
		for (int i = 1; i < ac; i++)
		{
			FILE *f = fopen(av[i], "r");
			if (!f)
				fprintf(stderr, "map error\n");
			else
			{
				solve(f);
				fclose(f);
			}
		}
	}
	return (0);
}