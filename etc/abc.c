#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <string.h>
#include <time.h>

// Target System
#define FND "/dev/fnd"            // 7-Segment FND
#define DOT "/dev/dot"            // Dot Matrix
#define TACT "/dev/tactsw"        // Tact Switch
#define LED "/dev/led"            // LED
#define DIP "/dev/dipsw"          // Dip Switch
#define CLCD "/dev/clcd"          // Character LCD

// 난이도에 따른 점의 개수
#define EASY 5
#define NORMAL 8
#define HARD 11

// 함수 선언부
void print_clcd(char *line1, char *line2);
void write_dot_matrix(int (*pattern)[2], int count, int time);
int dipsw_get_with_timer(int t_second);
int tactsw_get_with_timer(int t_second);
void led_on(int count);
int intro_key();
void generate_pattern(int level, int (*pattern)[2]);
void countdown();
void get_user_input(int (*user_input)[2], int count);
int check_pattern(int (*pattern)[2], int (*user_input)[2], int count);
void display_score(int score);
void game_over();
void winner();
void initialize_game();
void display_start_screen();
int select_level(); // 함수 선언부 수정
void display_leds(int level);
void start_game(int level);

// 전역 변수
int dipsw;
int leds;
int dot_mtx;
int tactsw;
int clcds;
int fnds;

// ChipLED 16진수 값
unsigned char led_array[] = {0xFF, 0xFE, 0xFC, 0xF8, 0xF0, 0xE0, 0xC0, 0x80, 0x00};
unsigned char fnd_num[4] = {0,};
unsigned char Time_Table[11] = {~0x3f, ~0x06, ~0x5b, ~0x4f, ~0x66, ~0x6d, ~0x7d, ~0x07, ~0x7f, ~0x67, ~0x00};

// 메모리 게임 패턴 저장
int pattern[HARD][2]; // 패턴 저장 배열
int user_input[HARD][2]; // 사용자 입력 저장 배열
int score = 0; // 누적 점수

int main() {
    initialize_game();
    while (1) {
        display_start_screen();
        int level = select_level(); // 함수 호출 수정
        char score_display[16];
        sprintf(score_display, "Score: %d", score);
        print_clcd(score_display, ""); // 점수 출력 시 두 번째 인수 추가
        display_leds(level);
        generate_pattern(level, pattern);
        write_dot_matrix(pattern, level, 5);
        countdown();
        get_user_input(user_input, level);
        if (check_pattern(pattern, user_input, level)) {
            score += (level == EASY) ? 5 : (level == NORMAL) ? 10 : 20;
            display_score(score);
            if (score >= 100) {
                winner();
                break;
            }
        } else {
            game_over();
            break;
        }
    }
    return 0;
}

void initialize_game() {
    srand(time(0));
}

void print_clcd(char *line1, char *line2) {
    clcds = open(CLCD, O_RDWR);
    if (clcds < 0) {
        printf("Can't open Character LCD.\n");
        exit(0);
    }

    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%-16s%-16s", line1, line2); // 두 줄을 16자씩 맞춰서 준비
    write(clcds, buffer, 32);
    close(clcds);
}

void write_dot_matrix(int (*pattern)[2], int count, int time) {
    dot_mtx = open(DOT, O_RDWR);
    if (dot_mtx < 0) {
        printf("Cannot open dot device\n");
        exit(0);
    }
    unsigned char dot_data[8] = {0};
    for (int i = 0; i < count; i++) {
        int x = pattern[i][0];
        int y = pattern[i][1];
        dot_data[y] |= (1 << x);
    }
    write(dot_mtx, dot_data, sizeof(dot_data));
    usleep(time * 1000000);
    close(dot_mtx);
}

int dipsw_get() {
    int dip_value = 0;
    unsigned char d = 0;
    if ((dipsw = open(DIP, O_RDWR)) < 0) {
        printf("dip open error");
        return 0;
    }
    read(dipsw, &d, sizeof(d));
    close(dipsw);
    dip_value = d;
    return dip_value;
}

int dipsw_get_with_timer(int t_second) {
    int selected_dip = 0;
    unsigned char d = 0;
    if (t_second <= 0) return 0;
    if ((dipsw = open(DIP, O_RDWR)) < 0) {
        printf("dip open error");
        return 0;
    }
    if ((fnds = open(FND, O_RDWR)) < 0) {
        printf("fnd open error");
        return 0;
    }
    for (int i = t_second; i > -1; i--) {
        for (int j = 100; j > 0; j--) {
            usleep(10000);
            read(dipsw, &d, sizeof(d));
            if (d != 0) {
                selected_dip = d;
                fnd_num[0] = Time_Table[10];
                fnd_num[1] = Time_Table[10];
                fnd_num[2] = Time_Table[10];
                fnd_num[3] = Time_Table[10];
                write(fnds, &fnd_num, sizeof(fnd_num));
                close(dipsw);
                close(fnds);
                return selected_dip;
            }
        }
        int s = i / 10;
        int ss = i % 10;
        fnd_num[0] = Time_Table[0];
        fnd_num[1] = Time_Table[0];
        fnd_num[2] = Time_Table[s];
        fnd_num[3] = Time_Table[ss];
        write(fnds, &fnd_num, sizeof(fnd_num));
    }
    fnd_num[0] = Time_Table[10];
    fnd_num[1] = Time_Table[10];
    fnd_num[2] = Time_Table[10];
    fnd_num[3] = Time_Table[10];
    write(fnds, &fnd_num, sizeof(fnd_num));
    close(dipsw);
    close(fnds);
    return 0;
}

int tactsw_get_with_timer(int t_second) {
    int selected_tact = 0;
    unsigned char b = 0;
    if (t_second <= 0) return 0;
    if ((tactsw = open(TACT, O_RDWR)) < 0) {
        printf("tact open error");
        return 0;
    }
    if ((fnds = open(FND, O_RDWR)) < 0) {
        printf("fnd open error");
        return 0;
    }
    for (int i = t_second; i > -1; i--) {
        for (int j = 100; j > 0; j--) {
            usleep(10000);
            read(tactsw, &b, sizeof(b));
            if (1 <= b && b <= 12) {
                selected_tact = b;
                fnd_num[0] = Time_Table[10];
                fnd_num[1] = Time_Table[10];
                fnd_num[2] = Time_Table[10];
                fnd_num[3] = Time_Table[10];
                write(fnds, &fnd_num, sizeof(fnd_num));
                close(tactsw);
                close(fnds);
                return selected_tact;
            }
        }
        int s = i / 10;
        int ss = i % 10;
        fnd_num[0] = Time_Table[0];
        fnd_num[1] = Time_Table[0];
        fnd_num[2] = Time_Table[s];
        fnd_num[3] = Time_Table[ss];
        write(fnds, &fnd_num, sizeof(fnd_num));
    }
    fnd_num[0] = Time_Table[10];
    fnd_num[1] = Time_Table[10];
    fnd_num[2] = Time_Table[10];
    fnd_num[3] = Time_Table[10];
    write(fnds, &fnd_num, sizeof(fnd_num));
    close(tactsw);
    close(fnds);
    return 0;
}

void led_on(int count) {
    leds = open(LED, O_RDWR);
    if (leds < 0) {
        printf("Can't open LED.\n");
        exit(0);
    }
    unsigned char data = led_array[count];
    write(leds, &data, sizeof(unsigned char));
    usleep(5000000);
    close(leds);
}

void generate_pattern(int level, int (*pattern)[2]) {
    int count = (level == EASY) ? EASY : (level == NORMAL) ? NORMAL : HARD;
    for (int i = 0; i < count; i++) {
        pattern[i][0] = rand() % 8;
        pattern[i][1] = rand() % 8;
    }
}

void countdown() {
    for (int i = 5; i >= 0; i--) {
        fnds = open(FND, O_RDWR);
        if (fnds < 0) {
            printf("fnd open error");
            return;
        }
        int s = i / 10;
        int ss = i % 10;
        fnd_num[0] = Time_Table[0];
        fnd_num[1] = Time_Table[0];
        fnd_num[2] = Time_Table[s];
        fnd_num[3] = Time_Table[ss];
        write(fnds, fnd_num, sizeof(fnd_num));
        close(fnds);
        usleep(1000000); // 1초 대기
    }
    fnds = open(FND, O_RDWR);
    if (fnds < 0) {
        printf("fnd open error");
        return;
    }
    fnd_num[0] = Time_Table[10];
    fnd_num[1] = Time_Table[10];
    fnd_num[2] = Time_Table[10];
    fnd_num[3] = Time_Table[10];
    write(fnds, fnd_num, sizeof(fnd_num));
    close(fnds);
}

void get_user_input(int (*user_input)[2], int count) {
    int x = 0, y = 0;
    unsigned char dot_data[8] = {0}; // 현재 Dot Matrix 상태

    dot_mtx = open(DOT, O_RDWR);
    if (dot_mtx < 0) {
        printf("Cannot open dot device\n");
        exit(0);
    }

    for (int i = 0; i < count; i++) {
        while (1) {
            // Dot Matrix 초기화 및 현재 점 표시
            memset(dot_data, 0, sizeof(dot_data));
            dot_data[y] |= (1 << x);
            write(dot_mtx, dot_data, sizeof(dot_data));

            int b = tactsw_get_with_timer(1);

            if (b == 2) { // Up
                y = (y - 1 + 8) % 8;
            } else if (b == 4) { // Right
                x = (x + 1) % 8;
            } else if (b == 6) { // Left
                x = (x - 1 + 8) % 8;
            } else if (b == 8) { // Down
                y = (y + 1) % 8;
            } else if (b == 5) { // Select
                user_input[i][0] = x;
                user_input[i][1] = y;
                dot_data[y] |= (1 << x); // 선택된 점을 유지
                write(dot_mtx, dot_data, sizeof(dot_data)); // 업데이트된 상태를 다시 기록
                break;
            }
            usleep(100000);
        }
    }
    close(dot_mtx);
}

int check_pattern(int (*pattern)[2], int (*user_input)[2], int count) {
    for (int i = 0; i < count; i++) {
        if (user_input[i][0] != pattern[i][0] || user_input[i][1] != pattern[i][1]) {
            return 0;
        }
    }
    return 1;
}

void display_score(int score) {
    char score_display[16];
    sprintf(score_display, "Score: %d", score);
    print_clcd(score_display, ""); // 빈 줄 추가
}

void game_over() {
    print_clcd("   Game Over   ", "");
    usleep(5000000);
    print_clcd("     Retry?    ", "   Yes    No   ");
    while (1) {
        int dip_value = dipsw_get(); 
        if (dip_value & 0x10) { // Dip Switch 5번 버튼을 누르면 -> YES
            main(); // 재시작
        } else if (dip_value & 0x20) { // Dip Switch 6번 버튼을 누르면 -> NO
            print_clcd("      END      ", "");
            exit(0); // 게임 종료
        }
    }
}

void winner() {
    print_clcd("Congratulations", "  You're won!  ");
    usleep(5000000);
    print_clcd("      END      ", "");
    exit(0);
}

void display_start_screen() {
    print_clcd("  Memory Game  ", "  Press Start  ");
    while (1) {
        if (dipsw_get() & 0x10) { // Dip Switch 5번 버튼을 누르면 시작
            break;
        }
        usleep(100000); // 잠시 대기
    }
}

int select_level() {
    print_clcd("  Select Mode  ", "Easy Normal Hard");
    while (1) {
        int dip_value = dipsw_get(); 
        if (dip_value & 0x01) { // Dip Switch 1번 버튼을 누르면
            return EASY;
        } else if (dip_value & 0x02) { // Dip Switch 2번 버튼을 누르면
            return NORMAL;
        } else if (dip_value & 0x04) { // Dip Switch 3번 버튼을 누르면
            return HARD;
        }
        usleep(100000); // 잠시 대기
    }
}

void display_leds(int level) {
    leds = open(LED, O_RDWR);
    if (leds < 0) {
        printf("Can't open LED.\n");
        exit(0);
    }
    unsigned char data = 0;
    if (level == EASY) {
        data = 0x01;
    } else if (level == NORMAL) {
        data = 0x03;
    } else if (level == HARD) {
        data = 0x07;
    }
    write(leds, &data, sizeof(unsigned char));
    close(leds);
}
