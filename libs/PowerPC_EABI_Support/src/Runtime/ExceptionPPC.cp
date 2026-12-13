#pragma exceptions on

#include "PowerPC_EABI_Support/Runtime/ExceptionPPC.h"
#include "PowerPC_EABI_Support/Runtime/MWCPlusLib.h"
#include "PowerPC_EABI_Support/Runtime/NMWException.h"
#include "PowerPC_EABI_Support/Runtime/__ppc_eabi_linker.h"
#include <exception>

#define RETURN_ADDRESS 4

typedef struct ThrowContext {
	double FPR[32];
	long GPR[32];
	long CR;
	char* SP;
	char* FP;
	char* throwSP;
	char* returnaddr;
	char* throwtype;
	void* location;
	void* dtor;
	CatchInfo* catchinfo;
} ThrowContext;

typedef struct MWExceptionInfo {
	ExceptionTableSmall* exception_record;
	char* current_function;
	char* action_pointer;
	char* code_section;
	char* data_section;
	char* TOC;
} MWExceptionInfo;

typedef struct FragmentInfo {
	ExceptionTableIndex* exception_start;
	ExceptionTableIndex* exception_end;
	char* code_start;
	char* code_end;
	char* data_start;
	char* data_end;
	char* TOC;
	int active;
} FragmentInfo;

typedef struct ProcessInfo {
	__eti_init_info* exception_info;
	char* TOC;
	int active;
} ProcessInfo;

typedef struct ActionIterator {
	MWExceptionInfo info;
	char* current_SP;
	char* current_FP;
	long current_R31;
} ActionIterator;

#define MAXFRAGMENTS 1
static ProcessInfo fragmentinfo[MAXFRAGMENTS];

typedef void (*DeleteFunc)(void*);

static void ExPPC_LongJump(ThrowContext* context, void* newRTOC, void* newPC);

int __register_fragment(struct __eti_init_info* info, char* TOC)
{
	ProcessInfo* f = fragmentinfo;
	int i;

	for (i = 0; i < MAXFRAGMENTS; i++, f++) {
		if (f->active == 0) {
			f->exception_info = info;
			f->TOC            = TOC;
			f->active         = 1;
			return i;
		}
	}

	return -1;
}

void __unregister_fragment(int fragmentID)
{
	ProcessInfo* f;

	if (fragmentID >= 0 && fragmentID < MAXFRAGMENTS) {
		f                 = &fragmentinfo[fragmentID];
		f->exception_info = 0;
		f->TOC            = 0;
		f->active         = 0;
	}
}

static int ExPPC_FindExceptionFragment(char* returnaddr, FragmentInfo* frag)
{
	ProcessInfo* f;
	int i;
	__eti_init_info* eti_info;

	for (i = 0, f = fragmentinfo; i < MAXFRAGMENTS; ++i, ++f) {
		if (f->active) {
			for (eti_info = f->exception_info;; ++eti_info) {
				if (eti_info->code_size == 0) {
					break;
				}

				if (returnaddr >= eti_info->code_start
				    && returnaddr < (char*)eti_info->code_start
				                        + eti_info->code_size) {
					frag->exception_start
					    = (ExceptionTableIndex*)eti_info->eti_start;
					frag->exception_end
					    = (ExceptionTableIndex*)eti_info->eti_end;
					frag->code_start = 0;
					frag->code_end   = 0;
					frag->data_start = 0;
					frag->data_end   = 0;
					frag->TOC        = f->TOC;
					frag->active     = f->active;
					return 1;
				}
			}
		}
	}

	return 0;
}

static void ExPPC_FindExceptionRecord(char* returnaddr, MWExceptionInfo* info)
{
	FragmentInfo* fragment;
	FragmentInfo frag;
	ExceptionTableIndex *exceptionindex, *p;
	unsigned long returnoffset;
	long i, m, n;

	info->exception_record = 0;
	info->action_pointer   = 0;

	if ((ExPPC_FindExceptionFragment(returnaddr, &frag)) == 0) {
		return;
	}

	fragment = &frag;

	info->code_section = fragment->code_start;
	info->data_section = fragment->data_start;
	info->TOC          = fragment->TOC;

	returnoffset   = returnaddr - fragment->code_start;
	exceptionindex = fragment->exception_start;
	for (i = 0, n = fragment->exception_end - fragment->exception_start;;) {
		if (i > n) {
			return;
		}

		p = &exceptionindex[m = (i + n) / 2];

		if (returnoffset < p->functionoffset) {
			n = m - 1;
		} else if (returnoffset
		           > p->functionoffset + ETI_GetFunctionSize(p->eti_field)) {
			i = m + 1;
		} else {
			break;
		}
	}

	info->current_function = fragment->code_start + p->functionoffset;
	info->exception_record
	    = ETI_GetDirectStore(p->eti_field)
	          ? (ExceptionTableSmall*)(&p->exceptionoffset)
	          : (ExceptionTableSmall*)(fragment->data_start
	                                   + p->exceptionoffset);

	returnoffset -= p->functionoffset;

	if (ET_IsLargeTable(info->exception_record->et_field)) {
		ExceptionTableLarge* etl = (ExceptionTableLarge*)info->exception_record;
		ExceptionRangeLarge* erl;

		for (erl = etl->ranges; erl->start != 0; erl++) {
			unsigned long range_end = erl->start + (erl->size * 4);

			if (erl->start <= returnoffset && range_end >= returnoffset) {
				info->action_pointer = (char*)etl + erl->action;
				break;
			}
		}
	} else {
		ExceptionTableSmall* ets = (ExceptionTableSmall*)info->exception_record;
		ExceptionRangeSmall* ers;

		for (ers = ets->ranges; ers->start != 0; ers++) {
			if (ers->start <= returnoffset && ers->end >= returnoffset) {
				info->action_pointer = (char*)ets + ers->action;
				break;
			}
		}
	}
}

static inline long ExPPC_PopR31(char* SP, MWExceptionInfo* info)
{
	double* FPR_save_area;
	long* GPR_save_area;
	int saved_GPRs, saved_FPRs;

	saved_FPRs    = ET_GetSavedFPRs(info->exception_record->et_field);
	FPR_save_area = (double*)(SP - saved_FPRs * 8);
	saved_GPRs    = ET_GetSavedGPRs(info->exception_record->et_field);
	GPR_save_area = (long*)FPR_save_area;
	if (saved_FPRs & 1) {
		GPR_save_area -= 2;
	}

	return GPR_save_area[-1];
}

static inline exaction_type ExPPC_CurrentAction(const ActionIterator* iter)
{
	if (iter->info.action_pointer == 0) {
		return EXACTION_ENDOFLIST;
	}

	return ((ex_destroylocal*)iter->info.action_pointer)->action
	     & EXACTION_MASK;
}

static exaction_type ExPPC_NextAction(ActionIterator* iter)
{
	exaction_type action;

	for (;;) {
		if (iter->info.action_pointer == 0
		    || ((action = ((ex_destroylocal*)iter->info.action_pointer)->action)
		        & EXACTION_ENDBIT)
		           != 0) {
			char *return_addr, *callers_SP;

			callers_SP = *(char**)iter->current_SP;

			if (ET_GetSavedGPRs(iter->info.exception_record->et_field)) {
				iter->current_R31 = ExPPC_PopR31(callers_SP, &iter->info);
			}

			return_addr = *(char**)(callers_SP + RETURN_ADDRESS);

			ExPPC_FindExceptionRecord(return_addr, &iter->info);

			if (iter->info.exception_record == 0) {
				std::terminate();
			}

			iter->current_SP = callers_SP;
			iter->current_FP
			    = (ET_GetHasFramePtr(iter->info.exception_record->et_field))
			          ? (char*)iter->current_R31
			          : iter->current_SP;

			if (iter->info.action_pointer == 0) {
				continue;
			}
		} else {
			switch (action) {
			case EXACTION_DESTROYLOCAL:
				iter->info.action_pointer += sizeof(ex_destroylocal);
				break;
			case EXACTION_DESTROYLOCALCOND:
				iter->info.action_pointer += sizeof(ex_destroylocalcond);
				break;
			case EXACTION_DESTROYLOCALPOINTER:
				iter->info.action_pointer += sizeof(ex_destroylocalpointer);
				break;
			case EXACTION_DESTROYLOCALARRAY:
				iter->info.action_pointer += sizeof(ex_destroylocalarray);
				break;
			case EXACTION_DESTROYBASE:
			case EXACTION_DESTROYMEMBER:
				iter->info.action_pointer += sizeof(ex_destroymember);
				break;
			case EXACTION_DESTROYMEMBERCOND:
				iter->info.action_pointer += sizeof(ex_destroymembercond);
				break;
			case EXACTION_DESTROYMEMBERARRAY:
				iter->info.action_pointer += sizeof(ex_destroymemberarray);
				break;
			case EXACTION_DELETEPOINTER:
				iter->info.action_pointer += sizeof(ex_deletepointer);
				break;
			case EXACTION_DELETEPOINTERCOND:
				iter->info.action_pointer += sizeof(ex_deletepointercond);
				break;
			case EXACTION_CATCHBLOCK:
				iter->info.action_pointer += sizeof(ex_catchblock);
				break;
			case EXACTION_CATCHBLOCK_32:
				iter->info.action_pointer += sizeof(ex_catchblock_32);
				break;
			case EXACTION_ACTIVECATCHBLOCK:
				iter->info.action_pointer += sizeof(ex_activecatchblock);
				break;
			case EXACTION_SPECIFICATION:
				iter->info.action_pointer
				    += sizeof(ex_specification)
				     + ((ex_specification*)iter->info.action_pointer)->specs
				           * sizeof(char*);
				break;
			default:
				std::terminate();
			}
		}

		action = ((ex_destroylocal*)iter->info.action_pointer)->action
		       & EXACTION_MASK;

		if (action == EXACTION_BRANCH) {
			iter->info.action_pointer
			    = ((char*)iter->info.exception_record)
			    + ((ex_branch*)iter->info.action_pointer)->target;
			action = ((ex_destroylocal*)iter->info.action_pointer)->action
			       & EXACTION_MASK;
		}

		return action;
	}
}

static char* ExPPC_PopStackFrame(ThrowContext* context, MWExceptionInfo* info)
{
	char *SP, *callers_SP;
	double* FPR_save_area;
	long* GPR_save_area;
	int saved_GPRs, saved_FPRs;
	int i, j;

	SP         = context->SP;
	callers_SP = *(char**)SP;

	saved_FPRs    = ET_GetSavedFPRs(info->exception_record->et_field);
	FPR_save_area = (double*)(callers_SP - saved_FPRs * 8);
	for (i = 32 - saved_FPRs, j = 0; i < 32; ++i, ++j) {
		context->FPR[i] = FPR_save_area[j];
	}

	saved_GPRs    = ET_GetSavedGPRs(info->exception_record->et_field);
	GPR_save_area = (long*)FPR_save_area;
	GPR_save_area -= saved_GPRs;
	for (i = 32 - saved_GPRs, j = 0; i < 32; ++i, ++j) {
		context->GPR[i] = GPR_save_area[j];
	}

	context->SP = callers_SP;
	return *(char**)(callers_SP + RETURN_ADDRESS);
}

static inline void ExPPC_DestroyLocal(ThrowContext* context, const ex_destroylocal* dl)
{
	DTORCALL_COMPLETE(dl->dtor, context->FP + dl->local);
}

static inline void ExPPC_DestroyLocalCond(ThrowContext* context,
                                   const ex_destroylocalcond* dlc)
{
	if (ex_destroylocalcond_GetRegCond(dlc->dlc_field)
	        ? (local_cond_type)context->GPR[dlc->cond]
	        : *(local_cond_type*)(context->FP + dlc->cond)) {
		DTORCALL_COMPLETE(dlc->dtor, context->FP + dlc->local);
	}
}

static inline void ExPPC_DestroyLocalPointer(ThrowContext* context,
                                      const ex_destroylocalpointer* dlp)
{
	void* pointer
	    = ex_destroylocalpointer_GetRegPointer(dlp->dlp_field)
	          ? (void*)context->GPR[dlp->pointer]
	          : *(void**)(context->FP + dlp->pointer);

	DTORCALL_COMPLETE(dlp->dtor, pointer);
}

static inline void ExPPC_DestroyLocalArray(ThrowContext* context,
                                    const ex_destroylocalarray* dla)
{
	char* ptr = context->FP + dla->localarray;
	long n    = dla->elements;
	long size = dla->element_size;

	for (ptr = ptr + size * n; n > 0; n--) {
		ptr -= size;
		DTORCALL_COMPLETE(dla->dtor, ptr);
	}
}

static inline void ExPPC_DestroyMember(ThrowContext* context,
                                const ex_destroymember* dm)
{
	char* objectptr
	    = ex_destroymember_GetRegPointer(dm->dm_field)
	          ? (char*)context->GPR[dm->objectptr]
	          : *(char**)(context->FP + dm->objectptr);

	DTORCALL_COMPLETE(dm->dtor, objectptr + dm->offset);
}

static inline void ExPPC_DestroyBase(ThrowContext* context, const ex_destroymember* dm)
{
	char* objectptr
	    = ex_destroymember_GetRegPointer(dm->dm_field)
	          ? (char*)context->GPR[dm->objectptr]
	          : *(char**)(context->FP + dm->objectptr);

	DTORCALL_PARTIAL(dm->dtor, objectptr + dm->offset);
}

static inline void ExPPC_DestroyMemberCond(ThrowContext* context,
                                    const ex_destroymembercond* dmc)
{
	char* objectptr
	    = ex_destroymembercond_GetRegPointer(dmc->dmc_field)
	          ? (char*)context->GPR[dmc->objectptr]
	          : *(char**)(context->FP + dmc->objectptr);
	int cond = ex_destroymembercond_GetRegCond(dmc->dmc_field)
	             ? (vbase_ctor_arg_type)context->GPR[dmc->cond]
	             : *(vbase_ctor_arg_type*)(context->FP + dmc->cond);

	if (cond) {
		DTORCALL_PARTIAL(dmc->dtor, objectptr + dmc->offset);
	}
}

static inline void ExPPC_DestroyMemberArray(ThrowContext* context,
                                     const ex_destroymemberarray* dma)
{
	char* objectptr
	    = ex_destroymemberarray_GetRegPointer(dma->dma_field)
	          ? (char*)context->GPR[dma->objectptr]
	          : *(char**)(context->FP + dma->objectptr);
	char* ptr = objectptr + dma->offset;
	long n    = dma->elements;
	long size = dma->element_size;

	for (ptr = ptr + size * n; n > 0; n--) {
		ptr -= size;
		DTORCALL_COMPLETE(dma->dtor, ptr);
	}
}

static inline void ExPPC_DeletePointer(ThrowContext* context,
                                const ex_deletepointer* dp)
{
	char* objectptr
	    = ex_deletepointer_GetRegPointer(dp->dp_field)
	          ? (char*)context->GPR[dp->objectptr]
	          : *(char**)(context->FP + dp->objectptr);

	((DeleteFunc)dp->deletefunc)(objectptr);
}

static inline void ExPPC_DeletePointerCond(ThrowContext* context,
                                    const ex_deletepointercond* dpc)
{
	char* objectptr
	    = ex_deletepointercond_GetRegPointer(dpc->dpc_field)
	          ? (char*)context->GPR[dpc->objectptr]
	          : *(char**)(context->FP + dpc->objectptr);
	int cond = ex_deletepointercond_GetRegCond(dpc->dpc_field)
	             ? (local_cond_type)context->GPR[dpc->cond]
	             : *(local_cond_type*)(context->FP + dpc->cond);

	if (cond) {
		((DeleteFunc)dpc->deletefunc)(objectptr);
	}
}

static void ExPPC_UnwindStack(ThrowContext* context, MWExceptionInfo* info,
                              void* catcher)
{
	exaction_type action;

#pragma exception_terminate

	for (;;) {
		if (info->action_pointer == 0) {
			char* return_addr;

			return_addr = ExPPC_PopStackFrame(context, info);
			ExPPC_FindExceptionRecord(return_addr, info);

			if (info->exception_record == 0) {
				std::terminate();
			}

			context->FP = (ET_GetHasFramePtr(info->exception_record->et_field))
			                ? (char*)context->GPR[31]
			                : context->SP;
			continue;
		}

		action = ((ex_destroylocal*)info->action_pointer)->action;

		switch (action & EXACTION_MASK) {
		case EXACTION_BRANCH:
			info->action_pointer = ((char*)info->exception_record)
			                     + ((ex_branch*)info->action_pointer)->target;
			break;
		case EXACTION_DESTROYLOCAL:
			ExPPC_DestroyLocal(context, (ex_destroylocal*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroylocal);
			break;
		case EXACTION_DESTROYLOCALCOND:
			ExPPC_DestroyLocalCond(context,
			                       (ex_destroylocalcond*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroylocalcond);
			break;
		case EXACTION_DESTROYLOCALPOINTER:
			ExPPC_DestroyLocalPointer(
			    context, (ex_destroylocalpointer*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroylocalpointer);
			break;
		case EXACTION_DESTROYLOCALARRAY:
			ExPPC_DestroyLocalArray(context,
			                        (ex_destroylocalarray*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroylocalarray);
			break;
		case EXACTION_DESTROYBASE:
			ExPPC_DestroyBase(context, (ex_destroymember*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroymember);
			break;
		case EXACTION_DESTROYMEMBER:
			ExPPC_DestroyMember(context, (ex_destroymember*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroymember);
			break;
		case EXACTION_DESTROYMEMBERCOND:
			ExPPC_DestroyMemberCond(context,
			                        (ex_destroymembercond*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroymembercond);
			break;
		case EXACTION_DESTROYMEMBERARRAY:
			ExPPC_DestroyMemberArray(
			    context, (ex_destroymemberarray*)info->action_pointer);
			info->action_pointer += sizeof(ex_destroymemberarray);
			break;
		case EXACTION_DELETEPOINTER:
			ExPPC_DeletePointer(context, (ex_deletepointer*)info->action_pointer);
			info->action_pointer += sizeof(ex_deletepointer);
			break;
		case EXACTION_DELETEPOINTERCOND:
			ExPPC_DeletePointerCond(context,
			                        (ex_deletepointercond*)info->action_pointer);
			info->action_pointer += sizeof(ex_deletepointercond);
			break;
		case EXACTION_CATCHBLOCK:
			if (catcher == (void*)info->action_pointer) {
				return;
			}
			info->action_pointer += sizeof(ex_catchblock);
			break;
		case EXACTION_CATCHBLOCK_32:
			if (catcher == (void*)info->action_pointer) {
				return;
			}
			info->action_pointer += sizeof(ex_catchblock_32);
			break;
		case EXACTION_ACTIVECATCHBLOCK: {
			CatchInfo* catchinfo;

			catchinfo = (CatchInfo*)(context->FP
			                         + ((ex_activecatchblock*)info->action_pointer)
			                               ->cinfo_ref);

			if (catchinfo->dtor) {
				if (context->location == catchinfo->location) {
					context->dtor = catchinfo->dtor;
				} else {
					DTORCALL_COMPLETE(catchinfo->dtor, catchinfo->location);
				}
			}
			info->action_pointer += sizeof(ex_activecatchblock);
		} break;
		case EXACTION_SPECIFICATION:
			if (catcher == (void*)info->action_pointer) {
				return;
			}
			info->action_pointer
			    += sizeof(ex_specification)
			     + ((ex_specification*)info->action_pointer)->specs
			           * sizeof(char*);
			break;
		default:
			std::terminate();
		}

		if (action & EXACTION_ENDBIT) {
			info->action_pointer = 0;
		}
	}
}

static inline int ExPPC_IsInSpecification(char* extype, ex_specification* spec)
{
	long i, offset;

	for (i = 0; i < spec->specs; i++) {
		if (__throw_catch_compare(extype, spec->spec[i], &offset)) {
			return 1;
		}
	}

	return 0;
}

extern void __unexpected(CatchInfo* catchinfo)
{
	ex_specification* unexp = (ex_specification*)catchinfo->stacktop;

#pragma exception_magic

	try {
		std::unexpected();
	} catch (...) {
		if (ExPPC_IsInSpecification(
		        (char*)((CatchInfo*)&__exception_magic)->typeinfo, unexp)) {
			throw;
		}

		if (ExPPC_IsInSpecification("!bad_exception!!", unexp)) {
			throw std::bad_exception();
		}

		if (ExPPC_IsInSpecification("!std::bad_exception!!", unexp)) {
			throw std::bad_exception();
		}
	}

	std::terminate();
}

static inline void ExPPC_HandleUnexpected(ThrowContext* context, MWExceptionInfo* info,
                                   ex_specification* unexp)
{
	CatchInfo* catchinfo;

#pragma exception_terminate

	ExPPC_UnwindStack(context, info, unexp);

	catchinfo           = (CatchInfo*)(context->FP + unexp->cinfo_ref);
	catchinfo->location = context->location;
	catchinfo->typeinfo = context->throwtype;
	catchinfo->dtor     = context->dtor;
	catchinfo->stacktop = unexp;

	ExPPC_LongJump(context, info->TOC, info->current_function + unexp->pcoffset);
}

static void ExPPC_ThrowHandler(ThrowContext* context)
{
	ActionIterator iter;
	MWExceptionInfo info;
	exaction_type action;
	CatchInfo* catchinfo;
	ex_catchblock* catchblock;
	ex_catchblock_32* catchblock_32;
	long offset;

	ExPPC_FindExceptionRecord(context->returnaddr, &info);

	if (info.exception_record == 0) {
		std::terminate();
	}

	context->FP = (ET_GetHasFramePtr(info.exception_record->et_field))
	                ? (char*)context->GPR[31]
	                : context->SP;

	if (context->throwtype == 0) {
		iter.info        = info;
		iter.current_SP  = context->SP;
		iter.current_FP  = context->FP;
		iter.current_R31 = context->GPR[31];

		for (action = ExPPC_CurrentAction(&iter);;
		     action = ExPPC_NextAction(&iter)) {
			switch (action) {
			case EXACTION_ACTIVECATCHBLOCK:
				break;
			case EXACTION_ENDOFLIST:
			case EXACTION_DESTROYLOCAL:
			case EXACTION_DESTROYLOCALCOND:
			case EXACTION_DESTROYLOCALPOINTER:
			case EXACTION_DESTROYLOCALARRAY:
			case EXACTION_DESTROYBASE:
			case EXACTION_DESTROYMEMBER:
			case EXACTION_DESTROYMEMBERCOND:
			case EXACTION_DESTROYMEMBERARRAY:
			case EXACTION_DELETEPOINTER:
			case EXACTION_DELETEPOINTERCOND:
			case EXACTION_CATCHBLOCK:
			case EXACTION_CATCHBLOCK_32:
			case EXACTION_SPECIFICATION:
				continue;
			case EXACTION_TERMINATE:
			default:
				std::terminate();
			}
			break;
		}

		catchinfo
		    = (CatchInfo*)(iter.current_FP
		                   + ((ex_activecatchblock*)iter.info.action_pointer)
		                         ->cinfo_ref);
		context->throwtype = (char*)catchinfo->typeinfo;
		context->location  = catchinfo->location;
		context->dtor      = 0;
		context->catchinfo = catchinfo;
	} else {
		context->catchinfo = 0L;
	}

	iter.info        = info;
	iter.current_SP  = context->SP;
	iter.current_FP  = context->FP;
	iter.current_R31 = context->GPR[31];

	for (action = ExPPC_CurrentAction(&iter);;
	     action = ExPPC_NextAction(&iter)) {
		switch (action) {
		case EXACTION_CATCHBLOCK_32:
			catchblock_32 = (ex_catchblock_32*)iter.info.action_pointer;
			if (__throw_catch_compare(context->throwtype,
			                          catchblock_32->catch_type, &offset)) {
				break;
			}
			continue;
		case EXACTION_CATCHBLOCK:
			catchblock = (ex_catchblock*)iter.info.action_pointer;
			if (__throw_catch_compare(context->throwtype, catchblock->catch_type,
			                          &offset)) {
				break;
			}
			continue;
		case EXACTION_SPECIFICATION:
			if (!ExPPC_IsInSpecification(
			        context->throwtype,
			        (ex_specification*)iter.info.action_pointer)) {
				ExPPC_HandleUnexpected(
				    context, &info,
				    (ex_specification*)iter.info.action_pointer);
			}
			continue;
		case EXACTION_ENDOFLIST:
		case EXACTION_DESTROYLOCAL:
		case EXACTION_DESTROYLOCALCOND:
		case EXACTION_DESTROYLOCALPOINTER:
		case EXACTION_DESTROYLOCALARRAY:
		case EXACTION_DESTROYBASE:
		case EXACTION_DESTROYMEMBER:
		case EXACTION_DESTROYMEMBERCOND:
		case EXACTION_DESTROYMEMBERARRAY:
		case EXACTION_DELETEPOINTER:
		case EXACTION_DELETEPOINTERCOND:
		case EXACTION_ACTIVECATCHBLOCK:
			continue;
		case EXACTION_TERMINATE:
		default:
			std::terminate();
		}
		break;
	}

	if (action == EXACTION_CATCHBLOCK_32) {
		catchblock_32 = (ex_catchblock_32*)iter.info.action_pointer;

		ExPPC_UnwindStack(context, &info, catchblock_32);

		catchinfo = (CatchInfo*)(context->FP + catchblock_32->cinfo_ref);
		catchinfo->location = context->location;
		catchinfo->typeinfo = context->throwtype;
		catchinfo->dtor     = context->dtor;

		if (*context->throwtype == '*') {
			catchinfo->sublocation = &catchinfo->pointercopy;
			catchinfo->pointercopy = *(long*)context->location + offset;
		} else {
			catchinfo->sublocation = (char*)context->location + offset;
		}

		ExPPC_LongJump(context, info.TOC,
		               info.current_function + catchblock_32->catch_pcoffset);
	} else {
		catchblock = (ex_catchblock*)iter.info.action_pointer;

		ExPPC_UnwindStack(context, &info, catchblock);

		catchinfo = (CatchInfo*)(context->FP + catchblock->cinfo_ref);
		catchinfo->location = context->location;
		catchinfo->typeinfo = context->throwtype;
		catchinfo->dtor     = context->dtor;

		if (*context->throwtype == '*') {
			catchinfo->sublocation = &catchinfo->pointercopy;
			catchinfo->pointercopy = *(long*)context->location + offset;
		} else {
			catchinfo->sublocation = (char*)context->location + offset;
		}

		ExPPC_LongJump(context, info.TOC,
		               info.current_function + catchblock->catch_pcoffset);
	}
}

extern void __end__catch(CatchInfo* catchinfo)
{
	if (catchinfo->location && catchinfo->dtor) {
		DTORCALL_COMPLETE(catchinfo->dtor, catchinfo->location);
	}
}

static asm void ExPPC_LongJump(register ThrowContext* context,
                               register void* newRTOC, register void* newPC)
{
#ifdef __MWERKS__ // clang-format off
	nofralloc
	mr r8, newPC
	mr r2, newRTOC
	lwz r0, context->CR
	mtcrf 255, r0
	lmw r13, context->GPR[13]
	lfd f14, context->FPR[14]
	lfd f15, context->FPR[15]
	lfd f16, context->FPR[16]
	lfd f17, context->FPR[17]
	lfd f18, context->FPR[18]
	lfd f19, context->FPR[19]
	lfd f20, context->FPR[20]
	lfd f21, context->FPR[21]
	lfd f22, context->FPR[22]
	lfd f23, context->FPR[23]
	lfd f24, context->FPR[24]
	lfd f25, context->FPR[25]
	lfd f26, context->FPR[26]
	lfd f27, context->FPR[27]
	lfd f28, context->FPR[28]
	lfd f29, context->FPR[29]
	lfd f30, context->FPR[30]
	lfd f31, context->FPR[31]
	mtlr r8
	lwz r1, context->throwSP
	lwz r3, context->SP
	lwz r3, 0(r3)
	stw r3, 0(r1)
	blr
#endif // clang-format on
}

asm void __throw(char* throwtype, void* location, void* dtor)
{
	ThrowContext throwcontext;

#ifdef __MWERKS__ // clang-format off
	fralloc

	stmw r13, throwcontext.GPR[13]
	stfd f14, throwcontext.FPR[14]
	stfd f15, throwcontext.FPR[15]
	stfd f16, throwcontext.FPR[16]
	stfd f17, throwcontext.FPR[17]
	stfd f18, throwcontext.FPR[18]
	stfd f19, throwcontext.FPR[19]
	stfd f20, throwcontext.FPR[20]
	stfd f21, throwcontext.FPR[21]
	stfd f22, throwcontext.FPR[22]
	stfd f23, throwcontext.FPR[23]
	stfd f24, throwcontext.FPR[24]
	stfd f25, throwcontext.FPR[25]
	stfd f26, throwcontext.FPR[26]
	stfd f27, throwcontext.FPR[27]
	stfd f28, throwcontext.FPR[28]
	stfd f29, throwcontext.FPR[29]
	stfd f30, throwcontext.FPR[30]
	stfd f31, throwcontext.FPR[31]
	mfcr r3
	stw r3, throwcontext.CR
	lwz r3, 0(r1)
	lwz r4, RETURN_ADDRESS(r3)
	stw r3, throwcontext.SP
	stw r3, throwcontext.throwSP
	stw r4, throwcontext.returnaddr
	lwz r3, throwtype
	stw r3, throwcontext.throwtype
	lwz r3, location
	stw r3, throwcontext.location
	lwz r3, dtor
	stw r3, throwcontext.dtor
	la r3, throwcontext
	bl ExPPC_ThrowHandler
	nop

	frfree
	blr
#endif // clang-format on
}
