// SPDX-License-Identifier: MIT
// Each rejection must leave the preceding visible pictures usable and
// permit an unmodified submission at exactly the same sequence number.
static unsigned rejects,stale;
static void invalid(renku_vld_control q,Picture p,Slice s,const uint8_t* nal)
{
	auto& x=q.in;
	renku_vld_part a[3];
	copyIn(a,x.address,sizeof(a));
	const unsigned size=s.slice_data_size;
	assert(size>16 && size<=sizeof(arena));
	static uint8_t data[sizeof(arena)];
	memcpy(data,nal,size);
	x.address=uintptr_t(a);
	a[0].address=uintptr_t(&p);
	a[1].address=uintptr_t(&s);
	a[2].address=uintptr_t(data);
	const auto reject=[&](Result error,uint64_t generation=epoch) {
		assert(session->stage(q,generation,copyIn)==error);
		assert(!session->front() && !session->nal());
		++rejects;
	};
	const auto flip=[&](auto& value,unsigned mask,Result error) {
		value^=mask;
		reject(error);
		value^=mask;
	};
	reject(Result::BindingError,epoch+1);
	flip(x.owner,1,Result::BindingError);
	flip(x.context,1,Result::BindingError);
	flip(x.sequence,1,Result::Sequence);
	flip(x.target,1024,Result::BindingError);
	flip(x.profile,RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10,Result::BindingError);
	flip(x.bytes,1,Result::Layout);
	flip(x.count,1,Result::Layout);
	flip(x.reserved,1,Result::Layout);
	flip(q.out.bytes,1,Result::Layout);
	flip(a[0].bytes,1,Result::Layout);
	flip(a[1].type,1,Result::Layout);
	a[2].address=UINT64_MAX-1;
	reject(Result::Layout);
	a[2].address=uintptr_t(data);
	for (unsigned i=0;i<4;++i) {
		unsigned step=0;
		auto failedCopy=[&](void* to,uint64_t from,size_t bytes) {
			if (step++!=i) return copyIn(to,from,bytes);
			memset(to,0xa5,bytes/2);
			return false;
		};
		assert(session->stage(q,epoch,failedCopy)==Result::Copy);
		assert(!session->front() && !session->nal());
		++rejects;
	}
	for (unsigned i=0;i<size;++i) assert(!arena[i]);
	Queue small(binding,arena,size-1);
	if (seen==1) {
		assert(small.stage(q,epoch,copyIn)==Result::Capacity);
		auto bad=binding;
		bad.targets[1]=bad.targets[0];
		Queue badTable(bad,arena,sizeof(arena));
		assert(badTable.stage(q,epoch,copyIn)==Result::BindingError);
		rejects+=2;
	}
	flip(p.CurrPic.picture_id,1,Result::Picture);
	flip(p.pic_width_in_luma_samples,8,Result::Picture);
	flip(p.bit_depth_chroma_minus8,2,Result::Picture);
	flip(p.bit_depth_luma_minus8,2,Result::Picture);
	flip(p.pic_fields.value,1u<<3,Result::Picture); // PCM
	flip(p.pic_fields.value,1u<<4,Result::Picture); // scaling list
	flip(p.pic_fields.value,1u<<11,Result::Picture); // weighted P
	flip(p.pic_fields.value,1u<<14,Result::Picture); // tiles
	flip(p.pic_fields.value,1u<<15,Result::Picture); // WPP
	flip(p.log2_min_luma_coding_block_size_minus3,128,Result::Picture);
	flip(p.log2_max_pic_order_cnt_lsb_minus4,128,Result::Picture);
	flip(p.CurrPic.pic_order_cnt,1,Result::Reference);
	if (p.slice_parsing_fields.bits.IdrPicFlag) {
		flip(p.ReferenceFrames[0].picture_id,1,Result::Reference);
		flip(p.st_rps_bits,1,Result::Reference);
	} else {
		auto& ref=p.ReferenceFrames[s.RefPicList[0][0]];
		flip(ref.picture_id,1,Result::Reference);
		flip(ref.pic_order_cnt,1,Result::Reference);
		flip(ref.flags,2,Result::Reference);
		flip(s.RefPicList[0][0],1,Result::Reference);
		flip(p.st_rps_bits,1,Result::Bitstream);
		flip(s.five_minus_max_num_merge_cand,1,Result::Bitstream);
		flip(data[3],64,Result::Bitstream); // POC LSB in these streams
	}
	flip(s.slice_data_size,1,Result::SliceFields);
	flip(s.slice_data_offset,1,Result::SliceFields);
	flip(s.slice_segment_address,1,Result::SliceFields);
	flip(s.LongSliceFlags.value,1,Result::SliceFields);
	flip(s.LongSliceFlags.value,2,Result::SliceFields);
	flip(s.num_ref_idx_l0_active_minus1,1,Result::SliceFields);
	flip(s.RefPicList[1][0],1,Result::SliceFields);
	flip(s.num_entry_point_offsets,1,Result::SliceFields);
	flip(s.slice_data_num_emu_prevn_bytes,1,Result::SliceFields);
	flip(s.collocated_ref_idx,1,Result::SliceFields);
	flip(s.slice_data_byte_offset,1,Result::Bitstream);
	flip(data[0],128,Result::Bitstream); // forbidden bit
	flip(data[1],1,Result::Bitstream); // temporal_id_plus1
	flip(data[2],128,Result::Bitstream); // first_slice_segment_in_pic_flag
	flip(data[s.slice_data_byte_offset-1],1,Result::Bitstream); // alignment
	memset(data+size-4,0,4);
	data[size-2]=1;
	reject(Result::Bitstream);
	data[size-2]=3;
	data[size-1]=4;
	reject(Result::Bitstream);
	for (unsigned i=0;i<size;++i) assert(!arena[i]);
}

static void pending(const renku_vld_control& raw)
{
	const auto t=session->front()->ticket;
	assert(session->stage(raw,epoch,copyIn)==Result::Busy);
	assert(!session->retire(t,false,true));
	auto changed=t;
	++changed.generation;
	assert(!session->retire(changed,true,true));
	changed=t;
	++changed.output.sequence;
	assert(!session->retire(changed,true,true));
	changed=t;
	++changed.output.target;
	assert(!session->retire(changed,true,true));
	assert(session->front() && session->nal());
	stale+=5;
}
