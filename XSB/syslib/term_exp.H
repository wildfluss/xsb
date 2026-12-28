/* File:      term_expansion.H
** Author(s): Kostis F. Sagonas
** Contact:   xsb-contact@cs.sunysb.edu
** 
** Copyright (C) The Research Foundation of SUNY, 1986, 1993-1998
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
** $Id: term_exp.H,v 1.1.1.1.12.1 2004/09/29 19:44:29 ruim Exp $
** 
*/


:- export term_expansion/2.

/* Compiler entry points and the public context accessors. */
:- export begin_source_expansion/3, end_source_expansion/1,
          push_expansion_file/1, pop_expansion_file/0,
          restart_source_expansion/1, expand_source_term/2,
          select_term_expansion/2, check_expansion_reentry/0,
          prolog_load_context/2, expansion_context/3.

:- import assertz/1, asserta/1, retract/1, retractall/1, (dynamic)/1 from assert.
:- import current_predicate/1, predicate_property/2 from curr_sym.
:- import member/2 from basics.
:- import gennum/1 from gensym.
:- import findall/3 from setof.
:- import check_atom/3, permission_error/4, instantiation_error/3,
          type_error/4 from error_handler.
:- import call/1, catch/3, throw/1, expand_term/2,
          var/1, nonvar/1, atom/1, functor/3, is_most_general_term/1,
          is_list/1, (:)/2, (',')/2, (import)/1, use_module/2 from standard.
/* Predicate indicators must use the same structure symbol as curr_sym. */
:- import (/)/2 from usermod.


/* ----------------- end of file term_expansion.H --------------------- */

