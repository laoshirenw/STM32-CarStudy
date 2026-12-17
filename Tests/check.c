#include <stdio.h>
#include "drive.h"
static int count;
#define CHECK(x) do { ++count; if (!(x)) {printf("FAIL %d: %s\n",__LINE__,#x); return 1;} } while(0)
static int pair(Wheels v,int l,int r) {return v.left==l && v.right==r;}
int main(void)
{
    Nav n;
    CHECK(Command(0x31)==0);
    CHECK(Command(0xff)==0);
    CHECK(Command(6)==6);
    CHECK(pair(Manual(1),2400,2400));
    CHECK(pair(Manual(2),-2400,-2400));
    CHECK(pair(Manual(3),-2400,2400));
    CHECK(pair(Manual(4),2400,-2400));
    CHECK(pair(Manual(0),0,0));
    CHECK(Pulse(90)==150);
    CHECK(Pulse(-1)==83);
    CHECK(Pulse(180)==216);
    CHECK(WidthUs(65000,624)==1160);
    CHECK(DistanceCm(1160)==20);
    CHECK(DistanceCm(0)==-1);
    CHECK(DistanceCm(23201)==-1);
    CHECK(DistanceCm(23200)==400);
    Nav_Reset(&n,6,0);
    Track(&n,9,10); CHECK(pair(n.out,2800,2800));
    Track(&n,13,20); CHECK(pair(n.out,2500,0));
    Track(&n,11,30); CHECK(pair(n.out,0,2500));
    Track(&n,14,40); CHECK(pair(n.out,3000,0));
    Track(&n,7,50); CHECK(pair(n.out,0,3000));
    Track(&n,12,60); CHECK(n.phase==ROLL && n.turn==1);
    Track(&n,12,260); CHECK(n.phase==HOLD && pair(n.out,0,0));
    Track(&n,12,760); CHECK(n.phase==SEEK && pair(n.out,3000,-3000));
    Track(&n,9,810); CHECK(n.phase==SEEK);
    Track(&n,9,860); CHECK(n.phase==FOLLOW);
    Track(&n,3,900); CHECK(n.phase==ROLL && n.turn==-1);
    Track(&n,3,1100); Track(&n,3,1600);
    CHECK(pair(n.out,-3000,3000));
    Track(&n,3,2800); CHECK(n.phase==FAULT && pair(n.out,0,0));
    Track(&n,9,2900); CHECK(n.phase==FAULT);
    Nav_Reset(&n,6,0); Track(&n,15,10); CHECK(n.phase==FAULT);
    Nav_Reset(&n,6,0); Track(&n,0,10); CHECK(n.phase==FAULT);
    Nav_Reset(&n,5,0);
    Avoid(&n,0,0,499); CHECK(!NeedPing(&n,499));
    Avoid(&n,0,0,500); CHECK(NeedPing(&n,500));
    Avoid(&n,1,21,520); CHECK(pair(n.out,2800,2800));
    Avoid(&n,1,20,600); CHECK(n.phase==LOOK_L && n.angle==150 && pair(n.out,0,0));
    CHECK(!NeedPing(&n,1099) && NeedPing(&n,1100));
    Avoid(&n,1,35,1110); CHECK(n.phase==LOOK_R && n.angle==30);
    Avoid(&n,1,35,1620); CHECK(n.phase==RECENTER && n.turn==-1 && n.angle==90);
    Avoid(&n,0,0,2120); CHECK(pair(n.out,-2600,-2600));
    Avoid(&n,0,0,2620); CHECK(n.phase==BRAKE && pair(n.out,0,0));
    Avoid(&n,0,0,2820); CHECK(pair(n.out,-2500,2500));
    Avoid(&n,0,0,3420); CHECK(n.phase==FRONT && pair(n.out,0,0));
    Avoid(&n,1,-1,3430); CHECK(n.phase==FAULT && pair(n.out,0,0));
    Nav_Reset(&n,5,UINT32_MAX-99);
    Avoid(&n,0,0,400); CHECK(n.phase==FRONT);
    Avoid(&n,1,18,420); Avoid(&n,1,23,930); Avoid(&n,1,68,1450);
    CHECK(n.turn==1);
    Nav_Reset(&n,0,1500); CHECK(pair(n.out,0,0) && n.angle==90);
    printf("PASS %d checks\n", count);
    return 0;
}
