#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>

#define DOT_DEVICE "/dev/dot"
#define clcd "/dev/clcd" // Character LCD
#define MAX_CLCD_BYTES 32 // CLCD에 쓰는 최대 바이트 수
#define fnd "/dev/fnd"  // 7-Segment FND 디바이스 경로
#define COUNTDOWN_TIME 5 // 카운트다운 시간 (초)
#define dip "/dev/dipsw"
#define led "/dev/led"
#define tact "/dev/tact"  // Tact Switch 디바이스 경로

int clcds;
int dip_d, dev;
unsigned char c;
int fd_dot, fd_dipsw;
unsigned char data[10];
int fd_led;
unsigned char led_status = 0;
unsigned char fnd_num[4];  // FND에 표시할 숫자를 저장할 배열
unsigned char Time_Table[11] = {0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90, 0xFF}; // 0-9와 모두 끄는 값

// 입출력 함수
void print(const char *P){
  clcds = open(clcd, O_RDWR);
  if(clcds < 0){
    printf("Can't open Character LCD.\n");
    exit(0);
  }
  write(clcds, P, strlen(P, MAX_CLCD_BYTES));
  close(clcds);
}

// 점수를 문자열로 변환하고 지정된 길이보다 작으면 앞에 '0'을 추가하는 함수
void scoreSpacer(int I, int space, char* buffer){
    snprintf(buffer, space + 1, "%0*d", space, I);
}

// 게임 시작 전 메뉴를 출력하는 함수
void startGame(){
    print("   Memory Game          Start  ");
    usleep(5000000);
}

// 모드 선택 화면 출력 함수
void displayMode(){
    print("Select Mode:        4x4 6x6 8x8  ");
    usleep(5000000);
}

// 난이도 선택 화면 출력 함수
void displayLevel(){
    print("Select Level:    Easy Normal Hard");
    usleep(5000000);
}

// 모드, 난이도, 점수 출력 함수
void displayGame(int mode, const char* difficulty, int score){
    char buffer[33];
    char scoreStr[5];
    scoreSpacer(score, 4, scoreStr);
    snprintf(buffer, sizeof(buffer), "%dx%d     %s Score   : %s  ", mode, mode, difficulty, scoreStr);
    print(buffer);
}

// 게임 오버 화면 출력 함수
void gameOver(int score){
    char buffer[33];
    char scoreStr[5];
    scoreSpacer(score, 4, scoreStr);
    snprintf(buffer, sizeof(buffer), "Score   : %s     Game Over    ", scoreStr);
    print(buffer);
}

// 재도전 여부 화면 출력 함수
void askRetry(){
    print("Try Again?         Yes   /   No  ");
    usleep(5000000);
}

// FND 초기화 함수
void reset_fnd(int fnd_fd) {
    for (int i = 0; i < 4; i++) {
        fnd_num[i] = Time_Table[10];  // FND 모두 끄기
    }
    write(fnd_fd, &fnd_num, sizeof(fnd_num));
}

// FND에 시간 표시 함수
void display_time_on_fnd(int fnd_fd, int seconds) {
    int s = seconds / 10;
    int ss = seconds % 10;
    fnd_num[0] = Time_Table[0];
    fnd_num[1] = Time_Table[0];
    fnd_num[2] = Time_Table[s];
    fnd_num[3] = Time_Table[ss];
    write(fnd_fd, &fnd_num, sizeof(fnd_num));
}

// dipsw_get_with_timer 함수에서 FND 초기화 및 시간 표시 추가
int dipsw_get_with_timer(int t_second) {
    int selected_dip = 0;
    unsigned char d = 0;
    int dipsw;
    int fnds;

    if (t_second <= 0) {
        return 0;
    }

    if ((dipsw = open(dip, O_RDWR)) < 0) {
        printf("dip open error");
        return 0;
    }

    if ((fnds = open(fnd, O_RDWR)) < 0) {
        printf("fnd open error");
        close(dipsw);
        return 0;
    }

    for (int i = 0; i < t_second * 100; i++) {
        read(dipsw, &d, sizeof(d));
        usleep(10000);  // 0.01초 지연

        if (1 <= d && d <= 128) {
            selected_dip = d;
            reset_fnd(fnds);
            close(dipsw);
            close(fnds);
            return selected_dip;
        }

        display_time_on_fnd(fnds, t_second - i / 100);
    }

    reset_fnd(fnds);
    close(dipsw);
    close(fnds);
    return 0;  // 제한 시간 종료
}

// tactsw_get_with_timer 함수에서 FND 초기화 및 시간 표시 추가
int tactsw_get_with_timer(int t_second) {
    int selected_tact = 0;
    unsigned char b = 0;
    int tactsw;
    int fnds;

    if (t_second <= 0) {
        return 0;
    }

    if ((tactsw = open(tact, O_RDWR)) < 0) {
        printf("tact open error");
        return 0;
    }

    if ((fnds = open(fnd, O_RDWR)) < 0) {
        printf("fnd open error");
        close(tactsw);
        return 0;
    }

    for (int i = 0; i < t_second * 100; i++) {
        read(tactsw, &b, sizeof(b));
        usleep(10000);  // 0.01초 지연

        if (1 <= b && b <= 12) {
            selected_tact = b;
            reset_fnd(fnds);
            close(tactsw);
            close(fnds);
            return selected_tact;
        }

        display_time_on_fnd(fnds, t_second - i / 100);
    }

    reset_fnd(fnds);
    close(tactsw);
    close(fnds);
    return 0;  // 제한 시간 종료
}

int randdot() {

    fd_dot = open(DOT_DEVICE, O_RDWR);
    if (fd_dot < 0) {
        printf("Device open error: %s\n", DOT_DEVICE);
        return -1;
    }

    fd_dipsw = open(dip, O_RDWR);
    if (fd_dipsw < 0) {
        printf("Device open error: %s\n", dip);
        return -1;
    }

    // 모든 LED를 끕니다.
    for (int i = 0; i < 10; i++) {
        data[i] = 0x00;
    }

    // 딥스위치의 상태를 읽습니다.
    unsigned char dipsw_status;
    read(fd_dipsw, &dipsw_status, 1);

    // 왼쪽 4개의 딥스위치 상태를 추출합니다.
    unsigned char left_status = dipsw_status & 0x0F;

    // 오른쪽 4개의 딥스위치 상태를 추출합니다.
    unsigned char right_status = dipsw_status & 0xF0;

    // 왼쪽 네 번째 딥스위치가 올라갔다면 게임을 종료합니다.
    if (left_status & 0x08) {
        break;
    }

    // 왼쪽 딥스위치의 상태에 따라 dot matrix의 크기를 결정합니다.
    int size;
    if (left_status == 0x00) {
        size = 2;
    } else if (left_status == 0x01) {
        size = 4;
    } else if (left_status == 0x03) {
        size = 6;
    } else if (left_status == 0x07) {
        size = 8;
    } else {
        continue;  // 딥스위치의 상태가 유효하지 않으면 다음 반복으로 넘어갑니다.
    }

// 딥스위치의 상태에 따라 생성할 점의 개수를 결정합니다.
    int num_points;
    if (right_status == 0x00) {
        num_points = 1;
    } else if (right_status == 0x10) {
        num_points = 3;
    } else if (right_status == 0x30) {
        num_points = 5;
    } else if (right_status == 0x70) {
        num_points = 8;
    } else {
        continue;  // 딥스위치의 상태가 유효하지 않으면 다음 반복으로 넘어갑니다.
    }

    // 랜덤한 점을 켭니다.
    for (int j = 0; j < num_points; j++) {
        int row = rand() % size;  // 0~(size-1) 사이의 랜덤한 행 번호 생성
        int col = rand() % size;  // 0~(size-1) 사이의 랜덤한 열 번호 생성
        data[row] |= (0x80 >> col);  // 해당 위치의 LED 켜기
    }

    write(fd_dot, &data, 10);  // LED 상태 업데이트
    write(fd_led, &led_status, 1);
        sleep(1);  // 1초 동안 대기

    close(fd_dot);
    close(fd_dipsw);
    return 0;
}

int main() {
    startGame();
    displayMode();
    displayLevel();
    randdot();
    

}