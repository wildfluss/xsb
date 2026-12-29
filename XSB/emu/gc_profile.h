/* File:      gc_profile.h
** Author(s): Luis Castro
** Contact:   xsb-contact@cs.sunysb.edu
** 
** Copyright (C) The Research Foundation of SUNY, 1986, 1993-1998
** Copyright (C) ECRC, Germany, 1990
** 
** XSB is free software; you can redistribute it and/or modify it under the
** terms of the GNU Library General Public License as published by the Free
** Software Foundation; either version 2 of the License, or (at your option)
** any later version.
** 
** XSB is distributed in the hope that it will be useful, but WITHOUT ANY
** WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
** FOR A PARTICULAR PURPOSE.  See the GNU Library General Public License for
** more details.
** 
** You should have received a copy of the GNU Library General Public License
** along with XSB; if not, write to the Free Software Foundation,
** Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
**
** $Id: gc_profile.h,v 1.18 2012-10-03 19:15:21 tswift Exp $
** 
*/

#ifdef XSB_HEAP_GC_PROFILE
#define GC_PROFILE_PRE_REPORT \
do { \
  /* first, run the heap & collect info */ \
  if (gc_profile.examine_data) { \
    CPtr cell_ptr; \
    size_t heap_traversed=0; \
    int i,tag; \
    gc_profile.functor = 0; \
    for (i=0; i<9; i++)  \
      gc_profile.tag_examined[i] = 0; \
    \
    stack_boundaries; \
    \
    for (cell_ptr = (CPtr) glstack.low; cell_ptr < hreg; cell_ptr++) { \
      heap_traversed++; \
      tag = cell_tag(*cell_ptr); \
      if (tag == XSB_REF || tag == XSB_REF1) { \
	if (points_into_heap((CPtr) *cell_ptr)) { \
	  if (cell_ptr == (CPtr) *cell_ptr) { \
	    ++gc_profile.tag_examined[8]; \
	  } else { \
	    gc_profile.tag_examined[tag]++; \
	  } \
	} else if (points_into_heap((CPtr) cell_ptr)) { \
	  gc_profile.functor++; \
	} else { \
	  fprintf(stddbg,"+++ outside pointer %p in %p.\n", \
		  *(CPtr*)cell_ptr, (CPtr)cell_ptr); \
	} \
      } else { \
	++gc_profile.tag_examined[tag]; \
      } \
    } \
    \
    fprintf(stddbg,"\n\n\n{GC} Prior to GC:\n"); \
    fprintf(stddbg,"{GC} Cells visited:\n"); \
    fprintf(stddbg, "{GC}    %zu variables.\n", gc_profile.tag_examined[8]); \
    fprintf(stddbg, "{GC}    %zu reference cells.\n",  \
	    gc_profile.tag_examined[XSB_REF] + gc_profile.tag_examined[XSB_REF1]); \
    fprintf(stddbg, "{GC}    %zu references from the local stack.\n", \
	    gc_profile.chain_from_ls); \
    fprintf(stddbg, "{GC}    %zu atom cells.\n", gc_profile.tag_examined[XSB_STRING]); \
    fprintf(stddbg, "{GC}    %zu integer cells.\n", gc_profile.tag_examined[XSB_INT]); \
    fprintf(stddbg, "{GC}    %zu float cells.\n", gc_profile.tag_examined[XSB_FLOAT]); \
    fprintf(stddbg, "{GC}    %zu list cells.\n", gc_profile.tag_examined[XSB_LIST]); \
    fprintf(stddbg, "{GC}    %zu structure cells.\n",  \
	    gc_profile.tag_examined[XSB_STRUCT]); \
    fprintf(stddbg, "{GC}    %zu functor cells.\n",gc_profile.functor); \
    fprintf(stddbg, "{GC}    %zu attributed variable cells.\n",  \
	    gc_profile.tag_examined[XSB_ATTV]); \
    fprintf(stddbg, "{GC}    %zu heap cells traversed.\n", \
	    heap_traversed); \
    \
  } \
  \
  if (gc_profile.count_chains) { \
    int i; \
    for (i=0; i<64; i++) \
      gc_profile.chains[i]=0; \
  } \
  \
  if (gc_profile.examine_data){  \
    int i; \
    for (i=0; i<9; i++) { \
      gc_profile.tag_examined[i]=0; \
      /*        tag_examined_current[i]=0; */ \
    }\
    gc_profile.chain_from_ls = gc_profile.functor = 0; \
    gc_profile.current_mark = gc_profile.deep_mark=0; \
    gc_profile.start_hbreg = cp_hreg(breg); \
    gc_profile.old_gens = ((size_t) gc_profile.start_hbreg - (size_t) glstack.low) /  \
      sizeof(CPtr); \
    gc_profile.current_gen = ((size_t) hreg - (size_t) gc_profile.start_hbreg) /  \
      sizeof(CPtr); \
    gc_profile.active_cps = 0; \
    gc_profile.frozen_cps = 0; \
  }\
} while(0)

#define INIT_GC_PROFILE \
  gc_profile.verbose_gc=pflags[VERBOSE_GC]; \
  gc_profile.examine_data=pflags[EXAMINE_DATA]; \
  gc_profile.count_chains=pflags[COUNT_CHAINS]

#define DECL_GC_PROFILE \
  double begin_slidetime, begin_copy_time

#define GC_PROFILE_START_SUMMARY \
do { \
    if (gc_profile.verbose_gc) { \
      fprintf(stddbg,"\n{GC} Heap gc - used = %td - left = %td - #gc = %d\n", \
	      hreg+1-(CPtr)glstack.low,ereg-hreg,num_gc);		\
    } \
} while(0)

/* Luis'
  fprintf(stddbg,"{GC} Heap gc - arity = %d - used = %d - left = %d - #gc = %d\n", 
	 arity,hreg+1-(CPtr)glstack.low,ereg-hreg,num_gc); 
*/

#define GC_PROFILE_MARK_SUMMARY \
do { \
    if (gc_profile.verbose_gc) { \
      fprintf(stddbg,"{GC} Heap gc - marking finished - #marked = %zu - start compact\n", \
		 marked); \
    }  \
} while (0)

#define GC_PROFILE_QUIT_MSG \
do { \
	if (gc_profile.verbose_gc) { \
	  fprintf(stddbg,"{GC} Heap gc - marked too much - quitting gc\n"); \
	} \
} while (0)

#define GC_PROFILE_SLIDE_START_TIME begin_slidetime = end_marktime

#define GC_PROFILE_SLIDE_FINAL_SUMMARY \
do { \
	if (gc_profile.verbose_gc) { \
	  fprintf(stddbg,"{GC} Heap gc end - mark time = %f; slide time = %f; total = %f\n", \
	  (double)(end_marktime - begin_marktime), \
	  (double)(end_slidetime - begin_slidetime), \
	  total_time_gc) ; \
	} \
} while(0)

#define GC_PROFILE_COPY_START_TIME begin_copy_time = end_marktime

#define GC_PROFILE_COPY_FINAL_SUMMARY \
do { \
	if (gc_profile.verbose_gc) { \
	  fprintf(stddbg,"{GC} Heap gc end - mark time = %f; copy_time = %f; total = %f\n", \
	   (double)(end_marktime - begin_marktime)*1000/CLOCKS_PER_SEC, \
	   (double)(end_copy_time - begin_copy_time)*1000/CLOCKS_PER_SEC, \
	   total_time_gc) ; \
	} \
} while(0)

#define GC_PROFILE_POST_REPORT \
do { \
  if (gc_profile.count_chains|gc_profile.examine_data) { \
    fprintf(stddbg, "\n{GC} Heap Garbage Collection #%d\n",num_gc); \
    fprintf(stddbg, "{GC} Heap early reset reclaimed %d cells.\n", \
	    heap_early_reset); \
    fprintf(stddbg, "{GC} Local early reset reclaimed %d cells.\n", \
	    ls_early_reset); \
  } \
\
  if (gc_profile.count_chains) { \
    int i; \
    fprintf(stddbg,"{GC} Reference Chains: \n"); \
    for (i=0; i<63; i++) \
      if (gc_profile.chains[i]) \
	fprintf(stddbg, "{GC}  chain[%d]=%zu\n",i,gc_profile.chains[i]); \
    if (gc_profile.chains[63]) \
      fprintf(stddbg, "{GC}  chain[63+]=%zu\n", gc_profile.chains[63]); \
  } \
\
  if (gc_profile.examine_data) { \
    fprintf(stddbg,"{GC} Active Choice-points: %zu\n", gc_profile.active_cps); \
    fprintf(stddbg,"{GC} Frozen Choice-points: %zu\n",gc_profile.frozen_cps); \
    fprintf(stddbg,"{GC} Local stack size: %td\n", ls_bot - ls_top); \
    fprintf(stddbg,"{GC} CP stack size: %td\n", cp_bot - cp_top); \
    fprintf(stddbg,"{GC} Trail stack size: %td\n", tr_top - tr_bot); \
    fprintf(stddbg,"{GC} Cells visited:\n"); \
    fprintf(stddbg, "{GC}    %zu variables.\n", gc_profile.tag_examined[8]); \
    fprintf(stddbg, "{GC}    %zu reference cells.\n",  \
	    gc_profile.tag_examined[XSB_REF] + gc_profile.tag_examined[XSB_REF1]); \
    fprintf(stddbg, "{GC}    %zu references from the local stack.\n", \
	    gc_profile.chain_from_ls); \
    fprintf(stddbg, "{GC}    %zu atom cells.\n", gc_profile.tag_examined[XSB_STRING]); \
    fprintf(stddbg, "{GC}    %zu integer cells.\n", gc_profile.tag_examined[XSB_INT]); \
    fprintf(stddbg, "{GC}    %zu float cells.\n", gc_profile.tag_examined[XSB_FLOAT]); \
    fprintf(stddbg, "{GC}    %zu list cells.\n", gc_profile.tag_examined[XSB_LIST]); \
    fprintf(stddbg, "{GC}    %zu structure cells.\n",  \
	    gc_profile.tag_examined[XSB_STRUCT]); \
    fprintf(stddbg, "{GC}    %zu functor cells.\n",gc_profile.functor); \
    fprintf(stddbg, "{GC}    %zu attributed variable cells.\n",  \
	    gc_profile.tag_examined[XSB_ATTV]); \
\
    if (gc_profile.current_gen > 0) \
      fprintf(stddbg, "{GC} Cells marked on current generation: %zu / %zu = %zu / 100\n", \
	      gc_profile.current_mark, gc_profile.current_gen, (gc_profile.current_mark*100/gc_profile.current_gen)); \
    if (gc_profile.old_gens > 0) \
      fprintf(stddbg, "{GC} Cells marked on deep generations: %zu / %zu = %zu / 100\n", \
	      gc_profile.deep_mark, gc_profile.old_gens, (gc_profile.deep_mark*100/gc_profile.old_gens)); \
    if (gc_profile.current_gen + gc_profile.old_gens > 0) \
      fprintf(stddbg, "{GC} Total cells marked: %zu / %zu = %zu / 100\n", \
	      gc_profile.deep_mark + gc_profile.current_mark, gc_profile.current_gen + gc_profile.old_gens, \
	      ((gc_profile.deep_mark+gc_profile.current_mark)*100/(gc_profile.current_gen+gc_profile.old_gens))); \
  } \
} while (0)
#else
#define GC_PROFILE_PRE_REPORT
#define INIT_GC_PROFILE
#define DECL_GC_PROFILE
#define GC_PROFILE_START_SUMMARY
#define GC_PROFILE_MARK_SUMMARY 
#define GC_PROFILE_QUIT_MSG
#define GC_PROFILE_SLIDE_START_TIME
#define GC_PROFILE_SLIDE_FINAL_SUMMARY
#define GC_PROFILE_COPY_START_TIME
#define GC_PROFILE_COPY_FINAL_SUMMARY
#define GC_PROFILE_POST_REPORT
#endif


#ifdef XSB_HEAP_GC_PROFILE
inline static void inspect_chain(CTXTdeclc CPtr cell_ptr)
{
  int tag;
  tag = cell_tag(*cell_ptr);

  if (gc_profile.count_chains) {
    if ((tag == XSB_REF || tag == XSB_REF1) &&
	points_into_heap((CPtr)*cell_ptr)) {
      int temp=0;
      CPtr ptr = (CPtr) *cell_ptr;
      if (points_into_ls(cell_ptr)) {
	temp++;
	ptr = (CPtr) follow(ptr);
	gc_profile.chain_from_ls++;
      }
      while (temp < 63 && isref(ptr) && points_into_heap(ptr) &&
	     ptr != (CPtr) follow(ptr)) {
	temp++;
	ptr = (CPtr) follow(ptr);
      }
      ++gc_profile.chains[temp];
    }
  }
}
    
inline static void inspect_ptr(CTXTdeclc CPtr cell_ptr)
{
  int tag;
  tag = cell_tag(*cell_ptr);
  
  inspect_chain(CTXTc cell_ptr);

  if (gc_profile.examine_data) {
    if (tag == XSB_REF || tag == XSB_REF1) {
      if (points_into_heap((CPtr) *cell_ptr)) {
	if (cell_ptr == (CPtr) *cell_ptr)
	  ++gc_profile.tag_examined[8];
	else
	  gc_profile.tag_examined[tag]++;
      }
      else if (points_into_heap((CPtr) cell_ptr))
	gc_profile.functor++;
      else
	fprintf(stddbg,"+++ outside pointer %p in %p.\n",
		*(CPtr*)cell_ptr, (CPtr)cell_ptr);
    } else
      ++gc_profile.tag_examined[tag];
    if (cell_ptr < gc_profile.start_hbreg)
      ++gc_profile.deep_mark;
    else
      ++gc_profile.current_mark;
  }
}  

#endif

/* the following cannot be "static inline" since it's used in
   emu/trace_xsb.c and also uses global variables in heap_xsb.c
   --lfcastro */
void print_gc_statistics(CTXTdecl)
{
  char *which = (slide) ? "sliding" : "copying" ;

  printf("%4d heap (%3d string) garbage collections by %s: collected %" UIntfmt " cells in %lf secs\n\n",
	 num_gc, num_sgc, which, total_collected, total_time_gc);
}


