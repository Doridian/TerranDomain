// SPEND(9, units.size()): nine calls whose results nobody uses. They make no code, but VC6 counts them: after so
// many small calls in a function it puts no more of them inline. Where the original calls something that ours would
// have inline, its source had something more that left nothing behind (an assertion or a log, perhaps). This stands
// for it, with as many calls as it takes, found by trying (docs/DECOMPILING.md).
// For the port it is nothing at all, so what is called must do nothing.
#ifndef COMMON_SPEND_H
#define COMMON_SPEND_H

#ifdef PORT
#define SPEND(count, call) ((void)0)
#else

#define SPEND(count, call) SPEND_##count(call)

// The container for functions that have none of their own (a file that uses it includes <vector>): it needn't
// exist, as nothing is left of the calls.
#define kNoItems (*(const std::vector<int> *)0)

// Add a number that is missing
#define SPEND_1(call) call
#define SPEND_2(call) call, call
#define SPEND_3(call) call, call, call
#define SPEND_4(call) call, call, call, call
#define SPEND_5(call) call, call, call, call, call
#define SPEND_6(call) call, call, call, call, call, call
#define SPEND_7(call) call, call, call, call, call, call, call
#define SPEND_8(call) call, call, call, call, call, call, call, call
#define SPEND_9(call) call, call, call, call, call, call, call, call, call
#define SPEND_10(call) call, call, call, call, call, call, call, call, call, call
#define SPEND_11(call) SPEND_10(call), SPEND_1(call)
#define SPEND_12(call) SPEND_10(call), SPEND_2(call)
#define SPEND_13(call) SPEND_10(call), SPEND_3(call)
#define SPEND_14(call) SPEND_10(call), SPEND_4(call)
#define SPEND_15(call) SPEND_10(call), SPEND_5(call)
#define SPEND_16(call) SPEND_10(call), SPEND_6(call)
#define SPEND_17(call) SPEND_10(call), SPEND_7(call)
#define SPEND_18(call) SPEND_10(call), SPEND_8(call)
#define SPEND_19(call) SPEND_10(call), SPEND_9(call)
#define SPEND_20(call) SPEND_10(call), SPEND_10(call)
#define SPEND_21(call) SPEND_20(call), SPEND_1(call)
#define SPEND_22(call) SPEND_20(call), SPEND_2(call)
#define SPEND_23(call) SPEND_20(call), SPEND_3(call)
#define SPEND_24(call) SPEND_20(call), SPEND_4(call)
#define SPEND_25(call) SPEND_20(call), SPEND_5(call)
#define SPEND_26(call) SPEND_20(call), SPEND_6(call)
#define SPEND_27(call) SPEND_20(call), SPEND_7(call)
#define SPEND_28(call) SPEND_20(call), SPEND_8(call)
#define SPEND_29(call) SPEND_20(call), SPEND_9(call)
#define SPEND_30(call) SPEND_10(call), SPEND_10(call), SPEND_10(call)
#define SPEND_31(call) SPEND_30(call), SPEND_1(call)
#define SPEND_32(call) SPEND_30(call), SPEND_2(call)
#define SPEND_33(call) SPEND_30(call), SPEND_3(call)
#define SPEND_34(call) SPEND_30(call), SPEND_4(call)
#define SPEND_35(call) SPEND_30(call), SPEND_5(call)
#define SPEND_36(call) SPEND_30(call), SPEND_6(call)
#define SPEND_37(call) SPEND_30(call), SPEND_7(call)
#define SPEND_38(call) SPEND_30(call), SPEND_8(call)
#define SPEND_39(call) SPEND_30(call), SPEND_9(call)
#define SPEND_40(call) SPEND_10(call), SPEND_10(call), SPEND_10(call), SPEND_10(call)
#define SPEND_44(call) SPEND_40(call), SPEND_4(call)
#define SPEND_48(call) SPEND_40(call), SPEND_8(call)
#define SPEND_50(call) SPEND_10(call), SPEND_10(call), SPEND_10(call), SPEND_10(call), SPEND_10(call)
#define SPEND_56(call) SPEND_50(call), SPEND_6(call)
#define SPEND_60(call) SPEND_50(call), SPEND_10(call)
#define SPEND_61(call) SPEND_60(call), SPEND_1(call)
#define SPEND_64(call) SPEND_60(call), SPEND_4(call)
#define SPEND_68(call) SPEND_60(call), SPEND_8(call)
#define SPEND_70(call) SPEND_50(call), SPEND_20(call)
#define SPEND_80(call) SPEND_50(call), SPEND_30(call)
#define SPEND_92(call) SPEND_50(call), SPEND_40(call), SPEND_2(call)
#define SPEND_100(call) SPEND_50(call), SPEND_50(call)

#endif

#endif
