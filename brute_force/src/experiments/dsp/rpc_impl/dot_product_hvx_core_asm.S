	.text
	.file	"dot_product_hvx_core_asm.S"
	.globl	dot_product_hvx_core_asm
	.balign 16
	.type	dot_product_hvx_core_asm,@function
dot_product_hvx_core_asm:
	{
		r6 = ##8421376
		r15 = r5
		allocframe(r29,#256):raw
	}
	{
		r5 = addasl(r0,r5,#2)
		r6 |= asl(r3,#2)
		r29 = and(r29,#-128)
		r9 = add(r6,#4)
	}
	{
		p0 = cmp.eq(r4,#0)
		allocframe(#0)
	}
	{
		r31:30 = deallocframe(r30):raw
	}
	{
		memd(r30+#-8) = r17:16
		memd(r30+#-16) = r19:18
	}
	{
		l2fetch(r0,r9)
	}
	{
		l2fetch(r5,r9)
	}
	{
		if (!p0) r28 = #0
		l2fetch(r2,r6)
	}
	{
		if (!p0) r14 = add(r1,#0)
		if (p0) jump:nt .outer_loop_cleanup
		if (!p0) r8 = memw(r30+#8)
	}
	{
		r11 = asl(r15,#1)
	}
	{
		r11 = addasl(r0,r11,#2)
		r13:12 = vaslw(r15:14,#2)
		r10 = sub(r4,r11)
		r14 = add(r2,#256)
	}
	{
		r1 = #64
		r5 = #32
		r2 = #16
		p0 = cmp.eq(r3,#0)
	}
	{
		r7:6 = combine(#8,#4)
	}
	.falign
.outer_loop:
	{
		p1 = cmp.gtu(r10,r28)
		if (!p1.new) jump:t .skip_prefetch
	}
	{
		r16 = addasl(r11,r28,#2)
	}
	{
		l2fetch(r16,r9)
	}
.skip_prefetch:
	{
		if (!p0) r17:16 = combine(r14,r8)
		if (p0) jump:nt .inner_loop_cleanup
	}
	{
		loop0(.inner_loop,r3)
		r18 = addasl(r0,r28,#2)
	}
	{
		v0 = vmem(r18+#0)
	}
	{
		v1 = vmem(r18+#1)
	}
	{
		v2 = vmem(r18+#2)
	}
	{
		v3 = vmem(r18+#3)
	}
	.falign
.inner_loop:
	{
		v5.qf32 = vmpy(v1.sf,v4.sf)
		v4.cur = vmem(r17+#-1)
	}
	{
		v7.qf32 = vmpy(v3.sf,v6.sf)
		v6.cur = vmem(r17+#1)
	}
	{
		v9.qf32 = vmpy(v2.sf,v8.sf)
		v8.cur = vmem(r17+#0)
	}
	{
		v11.qf32 = vmpy(v0.sf,v10.sf)
		r17 = add(r17,r13)
		v10.cur = vmem(r17+#-2)
	}
	{
		v12.qf32 = vadd(v9.qf32,v7.qf32)
	}
	{
		v13.qf32 = vadd(v11.qf32,v5.qf32)
	}
	{
		v14.qf32 = vadd(v13.qf32,v12.qf32)
	}
	{
		v23:22 = vshuff(v14,v14,r1)
	}
	{
		v15.qf32 = vadd(v22.qf32,v23.qf32)
	}
	{
		v25:24 = vshuff(v15,v15,r5)
	}
	{
		v16.qf32 = vadd(v24.qf32,v25.qf32)
	}
	{
		v27:26 = vshuff(v16,v16,r2)
	}
	{
		v17.qf32 = vadd(v26.qf32,v27.qf32)
	}
	{
		v29:28 = vshuff(v17,v17,r7)
	}
	{
		v18.qf32 = vadd(v28.qf32,v29.qf32)
	}
	{
		v31:30 = vshuff(v18,v18,r6)
	}
	{
		v19.qf32 = vadd(v30.qf32,v31.qf32)
	}
	{
		v20.sf = v19.qf32
		vmem(r29+#0) = v20.new
	}
	{
		r16 = add(r16,r12)
		r18 = memw(r29+#0)
		memw(r16+#0) = r18.new
	} :endloop0
.inner_loop_cleanup:
	{
		r8 = add(r8,#4)
		r28 = add(r28,r15)
		if (cmp.gtu(r4,r28.new)) jump:t .outer_loop
	}
.outer_loop_cleanup:
	{
		r17:16 = memd(r30+#-8)
		r19:18 = memd(r30+#-16)
	}
	{
		r31:30 = dealloc_return(r30):raw
	}
