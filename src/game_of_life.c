#include <ncurses.h>
#include <stdlib.h>

#define WIDTH 80
#define HEIGHT 25
#define BASE_SPEED 300
#define MIN_SPEED 10

void clear_field(int** arr);
void copy_matrix(int** src, int** dest, int rows, int cols);
void setup_ncurses_display(void);
void cleanup_ncurses_display(void);
void render_game_field(int** arr);
int calculate_living_neighbors(int** arr, int i, int j);
void compute_next_generation(int*** old_arr_p, int*** new_arr_p);
int process_user_input(int* delay);
void load_initial_configuration(int** arr, int rows, int cols);
int** create_matrix(int rows, int cols);
void free_matrix(int** arr, int rows);
void reset_stdin_to_keyboard();
void game_proccess();

int main(void) {
    game_proccess();
    return 0;
}

void clear_field(int** arr) {
    for (int row = 0; row < HEIGHT; row++) {
        for (int col = 0; col < WIDTH; col++) {
            arr[row][col] = 0;
        }
    }
}

void copy_matrix(int** src, int** dest, int rows, int cols) {
    clear_field(dest);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            dest[i][j] = src[i][j];
        }
    }
}

void setup_ncurses_display(void) {
    initscr();
    noecho();
    cbreak();
    nodelay(stdscr, TRUE);
    keypad(stdscr, TRUE);
    curs_set(0);
    timeout(BASE_SPEED);
}

void cleanup_ncurses_display(void) { endwin(); }

void render_game_field(int** arr) {
    clear();
    int rows = HEIGHT;
    int cols = WIDTH;
    mvprintw(0, 0, "----------------------------------------------------------------------------------");
    for (int i = 1; i < HEIGHT + 2; ++i) {
        mvaddch(i, 0, '|');
        mvaddch(i, 81, '|');
    }
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (arr[i][j] == 1) {
                mvaddch(i + 1, j + 1, '*');
            } else {
                mvaddch(i + 1, j + 1, ' ');
            }
        }
    }
    mvprintw(HEIGHT + 1, 0,
             "----------------------------------------------------------------------------------");
    mvprintw(HEIGHT + 2, 0, "A - Increase speed");
    mvprintw(HEIGHT + 3, 0, "Z - Decrease speed");
    mvprintw(HEIGHT + 4, 0, "Space - Exit");
    refresh();
}

int calculate_living_neighbors(int** arr, int i, int j) {
    int living_count = 0;

    for (int di = -1; di <= 1; di++) {
        for (int dj = -1; dj <= 1; dj++) {
            if (!(di == 0 && dj == 0)) {
                int ni = (i + di + HEIGHT) % HEIGHT;
                int nj = (j + dj + WIDTH) % WIDTH;
                living_count += arr[ni][nj];
            }
        }
    }

    return living_count;
}

void compute_next_generation(int*** old_arr_p, int*** new_arr_p) {
    int** old_arr = *old_arr_p;
    int** new_arr = *new_arr_p;

    for (int i = 0; i < HEIGHT; ++i) {
        for (int j = 0; j < WIDTH + 1; ++j) {
            int neighbors_alive = calculate_living_neighbors(old_arr, i, j);
            if (old_arr[i][j]) {
                new_arr[i][j] = (neighbors_alive == 2 || neighbors_alive == 3) ? 1 : 0;
            } else {
                new_arr[i][j] = neighbors_alive == 3 ? 1 : 0;
            }
        }
    }
    copy_matrix(new_arr, old_arr, HEIGHT, WIDTH);
}

int process_user_input(int* delay) {
    int user_input = getch();
    int should_continue = 1;

    if (user_input == 'a' || user_input == 'A') {
        if (*delay >= 300) {
            *delay -= 100;
        }
    } else if (user_input == 'z' || user_input == 'Z') {
        if (*delay <= 1000) {
            *delay += 100;
        }
    } else if (user_input == ' ') {
        should_continue = 0;
    }

    return should_continue;
}

void load_initial_configuration(int** arr, int rows, int cols) {
    char c;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols + 1; j++) {
            c = getchar();
            if (c == '1') {
                arr[i][j] = 1;
            } else if (c == '0') {
                arr[i][j] = 0;
            }
        }
    }
}

int** create_matrix(int rows, int cols) {
    int** arr = malloc(rows * sizeof(int*));
    for (int i = 0; i < rows; ++i) {
        arr[i] = calloc(cols, sizeof(int));
    }

    return arr;
}

void free_matrix(int** arr, int rows) {
    for (int i = 0; i < rows; ++i) {
        free(arr[i]);
    }
    free(arr);
}

void reset_stdin_to_keyboard() {
    if (!freopen("/dev/tty", "r", stdin)) {
        printf("Ошибка!");
    }
}

void game_proccess() {
    int** current_field = create_matrix(HEIGHT, WIDTH);
    int** next_field = create_matrix(HEIGHT, WIDTH);
    load_initial_configuration(current_field, HEIGHT, WIDTH);

    reset_stdin_to_keyboard();

    setup_ncurses_display();

    int flag = 1;
    int current_delay = BASE_SPEED;
    int* delay = &current_delay;
    do {
        render_game_field(current_field);
        compute_next_generation(&current_field, &next_field);

        if (!process_user_input(delay)) {
            flag = 0;
        }
        timeout(*delay);
    } while (flag);

    free_matrix(current_field, HEIGHT);
    free_matrix(next_field, HEIGHT);
    cleanup_ncurses_display();
}