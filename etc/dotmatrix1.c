#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define DOT_DEVICE "/dev/dot"
#define DIPSW_DEVICE "/dev/dipsw"

int main() {
    int fd_dot, fd_dipsw;
    unsigned char data[10];

    fd_dot = open(DOT_DEVICE, O_RDWR);
    if (fd_dot < 0) {
        printf("Device open error: %s\n", DOT_DEVICE);
        return -1;
    }

    fd_dipsw = open(DIPSW_DEVICE, O_RDWR);
    if (fd_dipsw < 0) {
        printf("Device open error: %s\n", DIPSW_DEVICE);
        return -1;
    }

    while (1) {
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
        sleep(1);  // 1초 동안 대기
    }

    close(fd_dot);
    close(fd_dipsw);
    return 0;
}
