	.text
	.file	"indexing_hvx_core_asm.S"
	.globl	indexing_hvx_core_asm       // -- Begin function indexing_hvx_core_asm
	.balign 16
	.type	indexing_hvx_core_asm,@function
indexing_hvx_core_asm:              // @indexing_hvx_core_asm
// %bb.0:                               // %entry
	{
		r9 = ##8421380
		r5 = #64
		r7:6 = combine(#16,#32)
	}
	{
		r4 = #8
		r3 = #4
		l2fetch(r0,r9)
	}
	{
		r12 = ##1597463007
		r8 = #1
		v12 = vmem(r0+#0)
	}
	{
		v14.qf32 = vmpy(v12.sf,v12.sf)
		r2 = #0
		r13 = ##1056964608
	}
	{
		v15.qf32 = vmpy(v13.sf,v13.sf)
		r15 = ##1610612863
		v13.cur = vmem(r0+#1)
	}
	{
		v17.qf32 = vmpy(v16.sf,v16.sf)
		p0 = cmp.gt(r1,#256)
		v16.cur = vmem(r0+#2)
	}
	{
		v19.qf32 = vmpy(v18.sf,v18.sf)
		q0 = vsetq(r2)
		v18.cur = vmem(r0+#3)
	}
	{
		if (p0) r2 = add(r1,##-256)
		v20.qf32 = vadd(v14.qf32,v15.qf32)
	}
	{
		v21.qf32 = vadd(v17.qf32,v19.qf32)
	}
	{
		v22.qf32 = vadd(v20.qf32,v21.qf32)
	}
	{
		v1:0 = vshuff(v22,v22,r5)
	}
	{
		v23.qf32 = vadd(v0.qf32,v1.qf32)
		v0 = vxor(v0,v0)
	}
	{
		v3:2 = vshuff(v23,v23,r6)
	}
	{
		v3 = vsplat(r12)
		v2 = vsplat(r13)
		v24.qf32 = vadd(v2.qf32,v3.qf32)
	}
	{
		if (p0) r12 = add(r0,##1024)
		if (p0) r2 = add(r2,#127)
		v5:4 = vshuff(v24,v24,r7)
	}
	{
		v25.qf32 = vadd(v4.qf32,v5.qf32)
	}
	{
		v7:6 = vshuff(v25,v25,r4)
	}
	{
		v26.qf32 = vadd(v6.qf32,v7.qf32)
	}
	{
		v9:8 = vshuff(v26,v26,r3)
	}
	{
		v27.qf32 = vadd(v8.qf32,v9.qf32)
	}
	{
		v28.sf = v27.qf32
	}
	{
		v31.qf32 = vmpy(v28.sf,v2.sf)
		v29.w = vasr(v28.w,r8)
	}
	{
		v30.w = vsub(v3.w,v29.w)
	}
	{
		v4.qf32 = vadd(v31.qf32,v0.sf)
	}
	{
		v1.qf32 = vmpy(v30.sf,v30.sf)
	}
	{
		v1 = vsplat(r15)
		v5.qf32 = vadd(v1.qf32,v0.sf)
	}
	{
		v6.qf32 = vmpy(v4.qf32,v5.qf32)
		v5 = vmem(r0+#5)
	}
	{
		v7.qf32 = vsub(v1.qf32,v6.qf32)
		v6 = vmem(r0+#4)
	}
	{
		v8.sf = v7.qf32
		v7 = vmem(r0+#6)
	}
	{
		v9.qf32 = vmpy(v30.sf,v8.sf)
	}
	{
		v10.qf32 = vadd(v9.qf32,v0.sf)
	}
	{
		v11.qf32 = vmpy(v10.qf32,v10.qf32)
	}
	{
		v30.qf32 = vadd(v11.qf32,v0.sf)
	}
	{
		v31.qf32 = vmpy(v4.qf32,v30.qf32)
	}
	{
		v14.qf32 = vsub(v1.qf32,v31.qf32)
	}
	{
		v15.qf32 = vmpy(v10.qf32,v14.qf32)
	}
	{
		v19.qf32 = vadd(v15.qf32,v0.sf)
	}
	{
		v26.qf32 = vmpy(v19.qf32,v19.qf32)
	}
	{
		v27.qf32 = vadd(v26.qf32,v0.sf)
	}
	{
		v28.qf32 = vmpy(v4.qf32,v27.qf32)
		v4 = vmem(r0+#7)
	}
	{
		v29.qf32 = vsub(v1.qf32,v28.qf32)
	}
	{
		v30.qf32 = vmpy(v19.qf32,v29.qf32)
	}
	{
		v31.sf = v30.qf32
	}
	{
		v12.qf32 = vmpy(v12.sf,v31.sf)
	}
	{
		v13.qf32 = vmpy(v13.sf,v31.sf)
	}
	{
		v16.qf32 = vmpy(v16.sf,v31.sf)
		v11.sf = v12.qf32
	}
	{
		v18.qf32 = vmpy(v18.sf,v31.sf)
		v9.sf = v13.qf32
	}
	{
		v10.sf = v16.qf32
	}
	{
		if (!p0) jump:nt .LBB2_3
		v8.sf = v18.qf32
	}
// %bb.1:                               // %for.body.preheader
	{
		r13 = lsr(r2,#7)
		r2 = #0
	}
	{
		loop0(.LBB2_2,r13)
	}
	.falign
.Ltmp0:                                 // Block address taken
.LBB2_2:                                // %for.body
                                        // =>This Inner Loop Header: Depth=1
	{
		v27.qf32 = vmpy(v6.sf,v6.sf)
		r13 = add(r12,#-1024)
	}
	{
		r14 = add(r12,#-896)
		l2fetch(r12,r9)
	}
	{
		v28.qf32 = vmpy(v5.sf,v5.sf)
		r15 = add(r12,#-768)
		r13 = add(r12,#-640)
		if (!q0) vmem(r13+#0) = v11
	}
	{
		v29.qf32 = vmpy(v7.sf,v7.sf)
		r2 = add(r2,#128)
		if (!q0) vmem(r14+#0) = v9
	}
	{
		v30.qf32 = vmpy(v4.sf,v4.sf)
		v31.qf32 = vadd(v27.qf32,v28.qf32)
		if (!q0) vmem(r15+#0) = v10
	}
	{
		if (!q0) vmem(r13+#0) = v8
	}
	{
		v14.qf32 = vadd(v29.qf32,v30.qf32)
	}
	{
		v15.qf32 = vadd(v31.qf32,v14.qf32)
	}
	{
		v13:12 = vshuff(v15,v15,r5)
	}
	{
		v17.qf32 = vadd(v12.qf32,v13.qf32)
	}
	{
		v27:26 = vshuff(v17,v17,r6)
	}
	{
		v19.qf32 = vadd(v26.qf32,v27.qf32)
	}
	{
		v29:28 = vshuff(v19,v19,r7)
	}
	{
		v20.qf32 = vadd(v28.qf32,v29.qf32)
	}
	{
		v31:30 = vshuff(v20,v20,r4)
	}
	{
		v21.qf32 = vadd(v30.qf32,v31.qf32)
	}
	{
		v21:20 = vshuff(v21,v21,r3)
	}
	{
		v22.qf32 = vadd(v20.qf32,v21.qf32)
	}
	{
		v23.sf = v22.qf32
	}
	{
		v26.qf32 = vmpy(v23.sf,v2.sf)
		v24.w = vasr(v23.w,r8)
	}
	{
		v25.w = vsub(v3.w,v24.w)
	}
	{
		v13.qf32 = vadd(v26.qf32,v0.sf)
	}
	{
		v20.qf32 = vmpy(v25.sf,v25.sf)
	}
	{
		v21.qf32 = vadd(v20.qf32,v0.sf)
	}
	{
		v22.qf32 = vmpy(v13.qf32,v21.qf32)
	}
	{
		v23.qf32 = vsub(v1.qf32,v22.qf32)
	}
	{
		v24.sf = v23.qf32
	}
	{
		v25.qf32 = vmpy(v25.sf,v24.sf)
	}
	{
		v26.qf32 = vadd(v25.qf32,v0.sf)
	}
	{
		v27.qf32 = vmpy(v26.qf32,v26.qf32)
	}
	{
		v29.qf32 = vadd(v27.qf32,v0.sf)
	}
	{
		v31.qf32 = vmpy(v13.qf32,v29.qf32)
	}
	{
		v14.qf32 = vsub(v1.qf32,v31.qf32)
	}
	{
		v15.qf32 = vmpy(v26.qf32,v14.qf32)
	}
	{
		v19.qf32 = vadd(v15.qf32,v0.sf)
	}
	{
		v26.qf32 = vmpy(v19.qf32,v19.qf32)
	}
	{
		v27.qf32 = vadd(v26.qf32,v0.sf)
	}
	{
		v28.qf32 = vmpy(v13.qf32,v27.qf32)
	}
	{
		v29.qf32 = vsub(v1.qf32,v28.qf32)
	}
	{
		v30.qf32 = vmpy(v19.qf32,v29.qf32)
	}
	{
		v9.sf = v30.qf32
	}
	{
		v8.qf32 = vmpy(v6.sf,v9.sf)
		v6 = vmem(r12++#1)
	}
	{
		v10.qf32 = vmpy(v5.sf,v9.sf)
		v5 = vmem(r12++#1)
	}
	{
		v31.qf32 = vmpy(v7.sf,v9.sf)
		v11.sf = v8.qf32
		v7 = vmem(r12++#1)
	}
	{
		v4.qf32 = vmpy(v4.sf,v9.sf)
		v9.sf = v10.qf32
	}
	{
		v10.sf = v31.qf32
	}
	{
		v8.sf = v4.qf32
		v4 = vmem(r12++#1)
	} :endloop0
.LBB2_3:                                // %for.end
	{
		r2 = addasl(r0,r2,#2)
		v12.qf32 = vmpy(v6.sf,v6.sf)
	}
	{
		v13.qf32 = vmpy(v5.sf,v5.sf)
		r0 = add(r2,#128)
		r1 = add(r2,#384)
	}
	{
		v16.qf32 = vmpy(v7.sf,v7.sf)
		if (!q0) vmem(r2+#0) = v11
	}
	{
		v18.qf32 = vmpy(v4.sf,v4.sf)
		v27.qf32 = vadd(v12.qf32,v13.qf32)
		if (!q0) vmem(r0+#0) = v9
	}
	{
		v28.qf32 = vadd(v16.qf32,v18.qf32)
	}
	{
		v29.qf32 = vadd(v27.qf32,v28.qf32)
	}
	{
		v23:22 = vshuff(v29,v29,r5)
	}
	{
		v30.qf32 = vadd(v22.qf32,v23.qf32)
	}
	{
		v25:24 = vshuff(v30,v30,r6)
	}
	{
		v31.qf32 = vadd(v24.qf32,v25.qf32)
	}
	{
		v23:22 = vshuff(v31,v31,r7)
	}
	{
		v14.qf32 = vadd(v22.qf32,v23.qf32)
	}
	{
		v25:24 = vshuff(v14,v14,r4)
	}
	{
		v15.qf32 = vadd(v24.qf32,v25.qf32)
	}
	{
		r3 = add(r0,#128)
		r0 = add(r2,#512)
		v27:26 = vshuff(v15,v15,r3)
	}
	{
		if (!q0) vmem(r3+#0) = v10
	}
	{
		r1 = add(r2,#640)
		v17.qf32 = vadd(v26.qf32,v27.qf32)
		if (!q0) vmem(r1+#0) = v8
	}
	{
		v19.sf = v17.qf32
	}
	{
		v2.qf32 = vmpy(v19.sf,v2.sf)
		v20.w = vasr(v19.w,r8)
	}
	{
		v3.w = vsub(v3.w,v20.w)
	}
	{
		v22.qf32 = vadd(v2.qf32,v0.sf)
	}
	{
		v21.qf32 = vmpy(v3.sf,v3.sf)
	}
	{
		v28.qf32 = vadd(v21.qf32,v0.sf)
	}
	{
		v29.qf32 = vmpy(v22.qf32,v28.qf32)
	}
	{
		v30.qf32 = vsub(v1.qf32,v29.qf32)
	}
	{
		v31.sf = v30.qf32
	}
	{
		v2.qf32 = vmpy(v3.sf,v31.sf)
	}
	{
		v3.qf32 = vadd(v2.qf32,v0.sf)
	}
	{
		v12.qf32 = vmpy(v3.qf32,v3.qf32)
	}
	{
		v14.qf32 = vadd(v12.qf32,v0.sf)
	}
	{
		v15.qf32 = vmpy(v22.qf32,v14.qf32)
	}
	{
		v16.qf32 = vsub(v1.qf32,v15.qf32)
	}
	{
		v17.qf32 = vmpy(v3.qf32,v16.qf32)
	}
	{
		v18.qf32 = vadd(v17.qf32,v0.sf)
	}
	{
		v19.qf32 = vmpy(v18.qf32,v18.qf32)
	}
	{
		v20.qf32 = vadd(v19.qf32,v0.sf)
	}
	{
		v21.qf32 = vmpy(v22.qf32,v20.qf32)
	}
	{
		v22.qf32 = vsub(v1.qf32,v21.qf32)
	}
	{
		v23.qf32 = vmpy(v18.qf32,v22.qf32)
	}
	{
		v24.sf = v23.qf32
	}
	{
		v25.qf32 = vmpy(v6.sf,v24.sf)
	}
	{
		v26.qf32 = vmpy(v5.sf,v24.sf)
	}
	{
		v28.qf32 = vmpy(v7.sf,v24.sf)
		v27.sf = v25.qf32
	}
	{
		v30.qf32 = vmpy(v4.sf,v24.sf)
		r0 = add(r2,#768)
		v29.sf = v26.qf32
		if (!q0) vmem(r0+#0) = v27
	}
	{
		r2 = add(r2,#896)
		v31.sf = v28.qf32
		if (!q0) vmem(r1+#0) = v29
	}
	{
		v4.sf = v30.qf32
		if (!q0) vmem(r0+#0) = v31
	}
	{
		jumpr r31
		if (!q0) vmem(r2+#0) = v4
	}