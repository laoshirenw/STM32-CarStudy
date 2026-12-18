/* Host test. Compile with App/drive.c only, outside the STM32 firmware. */
#include "drive.h"
#include <stdio.h>

static unsigned checks, failures;
#define CHECK(test) do { ++checks; if (!(test)) { ++failures; \
    printf("FAIL %s:%d %s\n", __func__, __LINE__, #test); } } while (0)

static int stopped(const Nav *n)
{
    return !n->out.left && !n->out.right;
}

static void short_right_turns(uint32_t t)
{
    Nav n;
    Nav_Reset(&n, CMD_AVOID, t);
    Avoid(&n, 0, -1, t += 500);
    Avoid(&n, 1, 12, ++t);
    CHECK(n.angle == 150 && stopped(&n));
    Avoid(&n, 1, 8, t += 500);
    CHECK(n.angle == 30 && stopped(&n));
    Avoid(&n, 1, 6, t += 500);
    CHECK(n.angle == 90 && stopped(&n));
    Avoid(&n, 0, 0, t += 500);
    Avoid(&n, 1, 10, ++t);
    CHECK(n.out.left < 0 && n.out.right < 0);
    Avoid(&n, 0, 0, t += 300);
    for (int j = 0; j < 4; j++) {
        CHECK(n.phase == BRAKE && stopped(&n));
        Avoid(&n, 0, 0, t += 200);
        CHECK(n.out.left == 2500 && n.out.right == -2500);
        Avoid(&n, 0, 0, t += 359);
        CHECK(n.out.left == 2500 && n.out.right == -2500);
        Avoid(&n, 0, 0, ++t);
        CHECK(stopped(&n) && NeedPing(&n, t));
        if (n.phase != FRONT) return;
        Avoid(&n, 1, 9, ++t);
    }
    CHECK(stopped(&n) && n.phase == WAIT_CLEAR);
    Avoid(&n, 1, 20, t += 80);
    CHECK(stopped(&n));
    Avoid(&n, 1, 21, t += 80);
    CHECK(stopped(&n));
    Avoid(&n, 1, 21, t += 80);
    CHECK(n.out.left > 0 && n.out.right > 0);
}

static void echo_retry(void)
{
    Nav n;
    Nav_Reset(&n, CMD_AVOID, 0);
    Avoid(&n, 0, -1, 500);
    Avoid(&n, 1, 50, 510);
    Avoid(&n, 1, 50, 590);
    CHECK(!stopped(&n));
    Avoid(&n, 1, -1, 700);
    CHECK(stopped(&n) && n.phase == RETRY_ECHO);
    Avoid(&n, 0, -1, 749);
    CHECK(stopped(&n) && !NeedPing(&n, 749));
    Avoid(&n, 0, -1, 750);
    CHECK(stopped(&n) && NeedPing(&n, 750));
    Avoid(&n, 1, 50, 755);
    CHECK(stopped(&n));
    Avoid(&n, 1, -1, 860);
    CHECK(stopped(&n));
    Avoid(&n, 0, -1, 910);
    Avoid(&n, 1, 50, 915);
    CHECK(stopped(&n));
    Avoid(&n, 1, 50, 995);
    CHECK(n.out.left > 0 && n.out.right > 0);
}

static void line_filter(int right, uint8_t glitch)
{
    Nav n;
    uint8_t inner = right ? 13 : 11;
    uint8_t edge = right ? 14 : 7;
    Nav_Reset(&n, CMD_TRACK, 0);
    Track(&n, glitch, 100);
    CHECK(stopped(&n));
    Nav_Reset(&n, CMD_TRACK, 0);
    Track(&n, 9, 100);
    Track(&n, glitch, 110);
    CHECK(n.out.left == 2800 && n.out.right == 2800);
    Track(&n, 9, 120);
    CHECK(!stopped(&n));
    Track(&n, glitch, 130);
    Track(&n, glitch == 0 ? 6 : 0, 140);
    CHECK(stopped(&n) && n.phase == WAIT_LINE);
    Track(&n, inner, 150);
    Track(&n, edge, 160);
    CHECK(stopped(&n));
    Track(&n, inner, 170);
    CHECK(n.phase == FOLLOW && !stopped(&n));
    CHECK((right ? n.out.right : n.out.left) == 1800);
    for (unsigned ms = 180; ms <= 250; ms += 10) Track(&n, edge, ms);
    CHECK((right ? n.out.right : n.out.left) == 1000);
    CHECK((right ? n.out.left : n.out.right) == 3000);
    Nav_Reset(&n, CMD_TRACK, 0);
    Track(&n, 15, 100);
    for (unsigned ms = 110; ms <= 310; ms += 10) {
        Track(&n, ms % 20 ? 11 : 13, ms);
        CHECK(stopped(&n));
    }
}

static void corner(int right, uint32_t t)
{
    Nav n;
    Nav_Reset(&n, CMD_TRACK, t);
    Track(&n, 9, t += 100);
    Track(&n, right ? 12 : 3, t += 10);
    Track(&n, 0, t + 10);
    CHECK(!stopped(&n) && n.phase == ROLL);
    for (unsigned dt = 20; dt <= 70; dt += 10) {
        Track(&n, 9, t + dt);
        CHECK(n.phase == ROLL && !stopped(&n));
    }
    Track(&n, 13, t + 80);
    Track(&n, 11, t + 90);
    CHECK(n.phase == ROLL && !stopped(&n));
    Track(&n, 9, t + 100);
    Track(&n, 9, t + 110);
    CHECK(n.phase == FOLLOW && !stopped(&n));
    Nav_Reset(&n, CMD_TRACK, t);
    Track(&n, 9, t += 100);
    Track(&n, right ? 12 : 3, t += 10);
    Track(&n, 9, t+10);
    Track(&n, 9, t+20);
    CHECK(n.phase == ROLL && !stopped(&n));
    for (unsigned dt=30; dt<=720; dt+=10) Track(&n, dt%20 ? 15 : 6, t+dt);
    CHECK(n.phase == WAIT_LINE && stopped(&n));
}

static void crossed_line(int right)
{
    Nav n;
    Nav_Reset(&n, CMD_TRACK, 0);
    Track(&n, 9, 100);
    Track(&n, right ? 12 : 3, 110);
    for (uint32_t t = 120; t <= 340; t += 10) Track(&n, 15, t);
    CHECK(n.phase == SEEK);
    uint8_t opposite = right ? 7 : 14;
    uint8_t same = right ? 14 : 7;
    Track(&n, opposite, 350);
    CHECK(n.phase == SEEK);
    Track(&n, same, 360);
    Track(&n, same, 370);
    CHECK(n.phase == SEEK);
    Track(&n, opposite, 380);
    CHECK(n.phase == SEEK);
    Track(&n, opposite, 390);
    CHECK(n.phase == FOLLOW);
    for (uint32_t t = 400; t <= 490; t += 10) Track(&n, opposite, t);
    CHECK(n.out.left > 0 && n.out.right > 0);
    CHECK(right ? n.out.left < n.out.right : n.out.left > n.out.right);
}

int main(void)
{
    short_right_turns(0);
    short_right_turns(UINT32_MAX - 2710);
    echo_retry();
    for (int right = 0; right <= 1; right++) {
        line_filter(right, 0);
        line_filter(right, 6);
        corner(right, 0);
        corner(right, UINT32_MAX-150);
        crossed_line(right);
    }
    printf("Navigation: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
