/*                -*- C++ -*-
 * Copyright (C) 2018 Felix Salfelder
 * Author: Felix Salfelder <felix@salfelder.org>
 *
 * This file is part of "Gnucap", the Gnu Circuit Analysis Package
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 *------------------------------------------------------------------
 * non-sophisticated verilog preprocessor stub
 * `define, `ifdef, `ifndef, constants only. enough for include guards.
 */
#include <c_comand.h>
#include <ap.h>
#include <globals.h>
#include <u_lang.h>
#include <stack>
#include <e_subckt.h>

extern std::stack<CARD*> owner_hack;
namespace {
/*--------------------------------------------------------------------------*/
class CMD_VPP_DEFINE : public CMD {
public:
	CMD_VPP_DEFINE() {
		_defs["GNUCAP"];
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{
		std::string what;
		cmd >> what;
		trace2("def", cmd.fullstring(), what);
		if(defined(what)){
			error(bPICKY, "already defined: %s\n", what.c_str());
		}else{
			_defs[what];
		}
	}
	bool defined(std::string const& what) const{
		bool v=_defs.find(what)!=_defs.end();
		trace2("defined", what, v);
		return v;
	}
	void undef(std::string const& what){
		auto v=_defs.find(what);
		if(v!=_defs.end()){
			_defs.erase(v);
		}else{
			error(bPICKY, "not defined: %s\n", what.c_str());
		}
	}
private:
	std::map<std::string, std::string> _defs;
} p_define;
DISPATCHER<CMD>::INSTALL d_define(&command_dispatcher, "`define", &p_define);
/*--------------------------------------------------------------------------*/
class CMD_VPP_IF : public CMD {
public:
	CMD_VPP_IF() : CMD(){
	}
	~CMD_VPP_IF() {
		trace1("~",_nest.size());
		assert(!_nest.size());
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope) {
		trace1("if", Scope);
		if(cmd.umatch("0 ")){
			if0(cmd, Scope);
		}else if(cmd.umatch("1 ")){
			if1(cmd, Scope);
		}else{ untested();
			incomplete();
		}
	}
public:
	void if0(CS& cmd, CARD_LIST* Scope){
		_nest.push(c_pend);
		if(find_active_branch(cmd, Scope)){
			// BUG could be "elsif 0"
			cond_block(cmd, Scope, false /* wrong? */);
		}else{
		}
	}
	void if1(CS& cmd, CARD_LIST* Scope){
		_nest.push(c_pend);
		cond_block(cmd, Scope, true);
	}
	void find_endif(CS& cmd){
		trace1("find_endif", cmd.fullstring());
		for (;;) {
			cmd.get_line("verilog-skip>");
			trace1("find_endif", cmd.fullstring());
			assert(_nest.size());
			
			if (cmd >> "`endif "){
				_nest.pop();
				break;
			}else if(_nest.top() != c_else){
			}else if(cmd >> "`else"){
				cmd.warn(bDANGER, 0, "double else?");
			}else if(cmd >> "`elsif"){
				cmd.warn(bDANGER, 0, "elsif after else?");
			}else{
			}
		}
	}
private:
	bool find_active_branch(CS& cmd, CARD_LIST* Scope){
		assert(_nest.size());
		for (;;) {
			cmd.get_line("verilog-skip>");
			trace1("cond", cmd.fullstring());
			if (cmd >> "`elsif ") {
				std::string w;
				cmd >> w;
				if(p_define.defined(w)){
					return true;
				}else{
					continue;
				}
			}else if (cmd >> "`else ") {
				_nest.top() = c_else;
				return true;
			}else if (cmd >> "`endif "){
				_nest.pop();
				return false;
			}
		}
	}
	// allow_else: we haven't seen an "else" yet.
	void cond_block(CS& cmd, CARD_LIST* scope, bool allow_else){

		BASE_SUBCKT* dummy=NULL;
		if(scope!=&CARD_LIST::card_list){
			assert(!owner_hack.empty());
			trace1("not toplevel, need dummy", scope->parent());
			dummy = prechecked_cast<BASE_SUBCKT*>(owner_hack.top());
			assert(dummy);
//			dummy->scope()->params()->set_try_again(scope->params());
		}else{
			trace0("no dummy");
		}

		assert(_nest.size());
		unsigned depth=_nest.size()-1;
		trace3("cond push ", cmd.fullstring(), allow_else, _nest.size());

		for (;;) {
			assert(OPT::language);
			cmd.get_line("gnucap->");

			trace2("parsing nested...", cmd.fullstring(), dummy);
			OPT::language->new__instance(cmd, dummy, scope);

			trace1("parsed...", cmd.fullstring());

			if(_nest.size()==depth){
				// past endif
				break;
			}else if(_nest.top()!=0){
				find_endif(cmd);
				break;
			}else{
			}
		}
	}
private:
	std::map<std::string, std::string> _defs;
public:
	enum status_t {
		c_pend = 0,
		c_done,
		c_else,
	};
	std::stack<status_t> _nest;
} p_if;
DISPATCHER<CMD>::INSTALL d0(&command_dispatcher, "`if", &p_if);
/*--------------------------------------------------------------------------*/
class CMD_VPP_ELSE : public CMD {
public:
	CMD_VPP_ELSE() : CMD(){
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope) {
		if(!p_if._nest.size()){
			cmd.warn(bDANGER, 0, "misplaced else");
		}else if(p_if._nest.top()==CMD_VPP_IF::c_else){ untested();
			unreachable();
		}else{
			// no further else please.
			// p_if._nest.pop();
			p_if._nest.top() = CMD_VPP_IF::c_else;
		}
	}
} p_else;
DISPATCHER<CMD>::INSTALL d_else(&command_dispatcher, "`else", &p_else);
/*--------------------------------------------------------------------------*/
class CMD_VPP_ENDIF : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope) {
		trace2("endif", cmd.fullstring(), p_if._nest.size());
		if(p_if._nest.size()){
			p_if._nest.pop();
		}else{
			cmd.warn(bDANGER, 0, "unmatched endif");
		}
	}
} p_endif;
DISPATCHER<CMD>::INSTALL d_endif(&command_dispatcher, "`endif", &p_endif);
/*--------------------------------------------------------------------------*/
class CMD_VPP_UNDEF : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{
		std::string what;
		cmd >> what;
		p_define.undef(what);
	}
} p_undef;
DISPATCHER<CMD>::INSTALL d_undef(&command_dispatcher, "`undef", &p_undef);
/*--------------------------------------------------------------------------*/
class CMD_VPP_IFDEF : public CMD {
public:
	CMD_VPP_IFDEF() : CMD(){
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{
		std::string what;
		cmd >> what;
		if (p_define.defined(what)){
			p_if.if1(cmd, Scope);
		}else{
			p_if.if0(cmd, Scope);
		}
	}
} p_ifdef;
DISPATCHER<CMD>::INSTALL d_ifdef(&command_dispatcher, "`ifdef", &p_ifdef);
/*--------------------------------------------------------------------------*/
class CMD_VPP_ELSIF : public CMD {
public:
	CMD_VPP_ELSIF() : CMD(){
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope) {
		if (!p_if._nest.size()){
			cmd.warn(bDANGER, 0, "misplaced `elsif");
		}else if(!p_if._nest.top()){
			// signal cond_block.
			trace2("elif?", cmd.fullstring(), p_if._nest.top());
			p_if._nest.top() = CMD_VPP_IF::c_done;
		}else if(p_if._nest.top() == CMD_VPP_IF::c_else){
			cmd.warn(bDANGER, 0, "`elsif after else?");
		}else{ untested();
			unreachable();
		}
	}
} p_elif;
DISPATCHER<CMD>::INSTALL d3(&command_dispatcher, "`elsif", &p_elif);
/*--------------------------------------------------------------------------*/
class CMD_VPP_IFNDEF : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{
		std::string what;
		cmd >> what;
		if (p_define.defined(what)){
			p_if.if0(cmd, Scope);
		}else{
			p_if.if1(cmd, Scope);
		}
	}
} p_ifndef;
DISPATCHER<CMD>::INSTALL d_ifndef(&command_dispatcher, "`ifndef", &p_ifndef);
/*--------------------------------------------------------------------------*/
}

// vim:noet
