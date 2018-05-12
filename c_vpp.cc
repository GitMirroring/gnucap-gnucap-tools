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

namespace {
/*--------------------------------------------------------------------------*/
class CMD_VPP_IF : public CMD {
public:
	CMD_VPP_IF() : CMD(){
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope) {
		trace1("if", Scope);
		bool tail=false;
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
		if(find_else(cmd)){
			cond_block(cmd, Scope, false);
		}else{ untested();
		}
	}
	void if1(CS& cmd, CARD_LIST* Scope){
		cond_block(cmd, Scope, true);
	}
private:
	void find_endif(CS& cmd){
		for (;;) {
			cmd.get_line("verilog-skip>");
			trace1("find_endif", cmd.fullstring());
			if (cmd >> "`else ") { untested();
				cmd.warn(bDANGER, 0, "unmatched else");
			}else if (cmd >> "`endif "){
				return;
			}
		}
	}
	bool find_else(CS& cmd){
		for (;;) {
			cmd.get_line("verilog-skip>");
			trace1("cond", cmd.fullstring());
			if (cmd >> "`else ") {
				return true;
			}else if (cmd >> "`endif "){ untested();
				return false;
			}
		}
	}
	void cond_block(CS& cmd, CARD_LIST* scope, bool allow_else){
		unsigned depth=_nest.size();
		trace3("cond push ", cmd.fullstring(), allow_else, _nest.size());
		_nest.push(allow_else);

		BASE_SUBCKT* dummy=NULL;
		if(scope!=&CARD_LIST::card_list){
			trace0("not toplevel, need dummy");
			dummy = dynamic_cast<BASE_SUBCKT*>(device_dispatcher.clone("subckt"));
		}else{
			trace0("no dummy");
		}

		for (;;) {

			assert(OPT::language);

			trace2("parse...", scope->parent(), scope);
			cmd.get_line("gnucap->");


//			nodes end up in wrong scope.
//			OPT::language->new__instance(cmd, NULL, scope);
//
//			workaround. stuff is now owned by dummy. but should be owned by the
//			owner of scope...
			OPT::language->new__instance(cmd, dummy, scope);

			trace1("parsed...", cmd.fullstring());

			// dummy->scope()->params()->set_try_again(scope->params());
			if(dummy){
				for (auto p : *(dummy->scope()->params())){
					trace2("PARAM", p.first, p.second.string());
					scope->params()->set(p.first, p.second.string());
				}
			}else{
			}

			if(_nest.size()==depth){
				return; // past endif
			}else if(_nest.top()==0){
				find_endif(cmd);
				_nest.pop();
				return;
			}else{
			}
		}

//		copy over parameters
//		dummy->scope->parameters to scope->parameters?
		if(dummy){ untested();
			assert(dummy->scope());
			for (auto p : *(dummy->scope()->params())){ untested();
				trace2("PARAMCP", p.first, p.second.string());
				unreachable(); // why?!
				//			scope->params()->set(p.first, p.second.string());
			}

			CARD* xx=dummy;
			delete xx;
		}else{ untested();
		}
	}
private:
	std::map<std::string, std::string> _defs;
public:
	std::stack<bool> _nest;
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
			cmd.warn(bDANGER, 0, "bogus else");
		}else if(!p_if._nest.top()){ untested();
			cmd.warn(bDANGER, 0, "no else allowed here");
		}else{
			p_if._nest.top()=false;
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
class CMD_VPP_DEFINE : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{
		std::string what;
		cmd >> what;
		trace2("def", cmd.fullstring(), what);
		_defs[what];
	}
	bool defined(std::string const& what) const{
		bool v=_defs.find(what)!=_defs.end();
		trace2("defined", what, v);
		return v;
	}
	void undef(std::string const& what){ untested();
		auto v=_defs.find(what);
		if(v!=_defs.end()){ untested();
			_defs.erase(v);
		}else{ untested();
			incomplete();
		}
	}
private:
	std::map<std::string, std::string> _defs;
} p_define;
DISPATCHER<CMD>::INSTALL d_define(&command_dispatcher, "`define", &p_define);
/*--------------------------------------------------------------------------*/
class CMD_VPP_UNDEF : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{ untested();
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
		}else{ untested();
			p_if.if0(cmd, Scope);
		}
	}
} p_ifdef;
DISPATCHER<CMD>::INSTALL d_ifdef(&command_dispatcher, "`ifdef", &p_ifdef);
/*--------------------------------------------------------------------------*/
class CMD_VPP_IFNDEF : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{ untested();
		std::string what;
		cmd >> what;
		if (p_define.defined(what)){ untested();
			p_if.if0(cmd, Scope);
		}else{ untested();
			p_if.if1(cmd, Scope);
		}
	}
} p_ifndef;
DISPATCHER<CMD>::INSTALL d_ifndef(&command_dispatcher, "`ifndef", &p_ifndef);
/*--------------------------------------------------------------------------*/
}

// vim:noet
