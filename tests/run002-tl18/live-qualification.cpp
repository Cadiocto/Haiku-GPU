// SPDX-License-Identifier: MIT
#include "NativeLiveQualification.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
int main()
{
	for (unsigned plan=1;plan<4;plan++) for(unsigned success=0;success<4;success++) {
		LiveQualification q;
		assert(!q.plan(0,plan) && !q.plan(7,4) && q.plan(7,plan) && !q.plan(7,plan));
		unsigned done=8,seen=0;
		if (plan==3) assert(!q.begin(7,8,1,done,2));
		for(unsigned i=1;i<=2;++i) {
			assert(!q.begin(9,8,1,done,i) && !q.begin(7,0,1,done,i));
			assert(!q.begin(7,8,0,done,i) && !q.begin(7,8,1,UINT64_MAX,i));
			if (!(plan&i)) { assert(!q.begin(7,8,1,done,i)); continue; }
			if (seen) assert(!q.begin(7,8,2,done,i) && !q.begin(7,9,1,done,i));
			assert(q.begin(7,8,1,done,i) && !q.begin(7,8,1,done,i));
			assert(!q.resume(7,8,1,done+1) && !q.ready());
			assert(q.finish(true,i&success) && !q.finish(true,true));
			assert(!q.resume(7,8,2,done+1) && !q.ready());
			seen|=i;
			assert(q.resume(7,8,1,++done)==(seen==plan));
			assert(!q.begin(7,8,1,done,i));
		}
		assert(q.ready()==(success&plan) && !q.pending() && !q.resume(7,8,1,done));
	}
	for (unsigned fail=0;fail<4;fail++) {
		LiveQualification q;
		assert(q.plan(7,1) && q.begin(7,8,1,9,1));
		assert(q.finish(fail!=0,true)==(fail!=0));
		assert(!q.resume(fail==1?4:7,fail==2?7:8,1,fail==3?11:10));
		assert(!q.ready() && !q.pending() && !q.resume(7,8,1,10));
	}
	const char* iris="/boot/system/data/n150-va/iris-client";
	const char* video="/boot/system/data/n150-va/n150-va-direct";
	assert(LiveRecipient::roleOf(iris,iris)==1 && LiveRecipient::roleOf(video,video)==2);
	assert(LiveRecipient::roleOf("/boot/system/data/n150-va/iris-client --compute-iris",iris)==1);
	assert(!LiveRecipient::roleOf("/boot/system/data/n150-va/iris-client-copy",iris));
	assert(!LiveRecipient::roleOf(video,iris) && !LiveRecipient::roleOf("iris-client",iris));
	LiveRecipient t{54,61,21,1};
	assert(t.same(t) && !t.same({54,60,21,1}) && !t.same({51,61,21,1})
		&& !t.same({54,61,20,1}) && !t.same({54,61,21,2}));
	puts("PASS live qualification: engine subsets, cold refusal, exact BCS resume, ownership and image changes");
}
