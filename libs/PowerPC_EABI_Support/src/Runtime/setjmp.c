#ifdef __cplusplus
extern "C" {
#endif

typedef struct __jmp_buf {
	unsigned long pc;
	unsigned long cr;
	unsigned long sp;
	unsigned long rtoc;
	unsigned long reserved;
	unsigned long gprs[19];
	double fprs[18];
	double fpscr;
} __jmp_buf;

asm int __setjmp(register __jmp_buf* env)
{
#ifdef __MWERKS__ // clang-format off
	nofralloc
	mflr r5
	mfcr r6
	stw r5, 0(r3)
	stw r6, 4(r3)
	stw r1, 8(r3)
	stw r2, 12(r3)
	stmw r13, 20(r3)
	mffs f0
	stfd f14, 96(r3)
	stfd f15, 104(r3)
	stfd f16, 112(r3)
	stfd f17, 120(r3)
	stfd f18, 128(r3)
	stfd f19, 136(r3)
	stfd f20, 144(r3)
	stfd f21, 152(r3)
	stfd f22, 160(r3)
	stfd f23, 168(r3)
	stfd f24, 176(r3)
	stfd f25, 184(r3)
	stfd f26, 192(r3)
	stfd f27, 200(r3)
	stfd f28, 208(r3)
	stfd f29, 216(r3)
	stfd f30, 224(r3)
	stfd f31, 232(r3)
	stfd f0, 240(r3)
	li r3, 0
	blr
#endif // clang-format on
}

asm void longjmp(register __jmp_buf* env, register int val)
{
#ifdef __MWERKS__ // clang-format off
	nofralloc
	lwz r5, 0(r3)
	lwz r6, 4(r3)
	mtlr r5
	mtcrf 255, r6
	lwz r1, 8(r3)
	lwz r2, 12(r3)
	lmw r13, 20(r3)
	lfd f14, 96(r3)
	lfd f15, 104(r3)
	lfd f16, 112(r3)
	lfd f17, 120(r3)
	lfd f18, 128(r3)
	lfd f19, 136(r3)
	lfd f20, 144(r3)
	lfd f21, 152(r3)
	lfd f22, 160(r3)
	lfd f23, 168(r3)
	lfd f24, 176(r3)
	lfd f25, 184(r3)
	lfd f26, 192(r3)
	lfd f27, 200(r3)
	lfd f28, 208(r3)
	lfd f29, 216(r3)
	lfd f30, 224(r3)
	lfd f0, 240(r3)
	lfd f31, 232(r3)
	cmpwi r4, 0
	mr r3, r4
	mtfsf 255, f0
	bnelr
	li r3, 1
	blr
#endif // clang-format on
}

#ifdef __cplusplus
}
#endif
