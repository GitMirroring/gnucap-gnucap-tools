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
#include "e_card.h" // vile hack. make _subckt public.
#include <c_comand.h>
#include <ap.h>
#include <globals.h>
#include <u_lang.h>
#include <stack>
#include <e_subckt.h>

namespace {
/*--------------------------------------------------------------------------*/
class CONDITIONAL : public BASE_SUBCKT {
public: // construct
	CONDITIONAL(CARD_LIST* scope)
		: BASE_SUBCKT(), _scope(scope)
	{ untested();
		set_owner(NULL);
		_subckt = scope;
	}
	~CONDITIONAL(){ untested();
		_subckt = NULL;
	}
private:
  CARD* clone()const{ untested();
	  unreachable();
	  return NULL;
  }
  std::string value_name()const { untested();
	  unreachable();
	  return "";
  }
  std::string port_name(int i)const{ untested();
	  unreachable();
	  return "dunno";
  }
  bool print_type_in_spice()const { return false; }
public:
	CARD_LIST* scope(){ untested();
		assert(_scope);
		return _scope;
	}
	CARD_LIST const* scope() const{ untested();
		assert(_scope);
		return _scope;
	}
private:
	CARD_LIST* _scope;
};
/*--------------------------------------------------------------------------*/
class CMD_VPP_IF : public CMD {
public:
	CMD_VPP_IF() : CMD(){ untested();
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope) { untested();
		trace1("if", Scope);
		if(cmd.umatch("0 ")){ untested();
			if0(cmd, Scope);
		}else if(cmd.umatch("1 ")){ untested();
			if1(cmd, Scope);
		}else{ untested();
			incomplete();
		}
	}
public:
	void if0(CS& cmd, CARD_LIST* Scope){ untested();
		if(find_else(cmd)){ untested();
			cond_block(cmd, Scope, false);
		}else{ untested();
		}
	}
	void if1(CS& cmd, CARD_LIST* Scope){ untested();
		cond_block(cmd, Scope, true);
	}
private:
	void find_endif(CS& cmd){ untested();
		for (;;) { untested();
			cmd.get_line("verilog-skip>");
			trace1("find_endif", cmd.fullstring());
			if (cmd >> "`else ") { untested();
				cmd.warn(bDANGER, 0, "unmatched else");
			}else if (cmd >> "`endif "){ untested();
				return;
			}
		}
	}
	bool find_else(CS& cmd){ untested();
		for (;;) { untested();
			cmd.get_line("verilog-skip>");
			trace1("cond", cmd.fullstring());
			if (cmd >> "`else ") { untested();
				return true;
			}else if (cmd >> "`endif "){ untested();
				return false;
			}
		}
	}
	void cond_block(CS& cmd, CARD_LIST* scope, bool allow_else){ untested();
		unsigned depth=_nest.size();
		trace3("cond push ", cmd.fullstring(), allow_else, _nest.size());
		_nest.push(allow_else);

		BASE_SUBCKT* dummy=NULL;
		if(scope!=&CARD_LIST::card_list){ untested();
			trace1("not toplevel, need dummy", scope->parent());
			dummy = new CONDITIONAL(scope);
//			dummy->scope()->params()->set_try_again(scope->params());
		}else{ untested();
			trace0("no dummy");
		}

		for (;;) { untested();
			assert(OPT::language);
			cmd.get_line("gnucap->");

//			nodes end up in wrong scope.
//			OPT::language->new__instance(cmd, NULL, scope);
//
//			workaround. stuff is now owned by dummy. but should be owned by the
//			owner of scope...
//         BUG: dummy->scope must be scope.
			trace2("parsing nested...", cmd.fullstring(), dummy);
			OPT::language->new__instance(cmd, dummy, scope);

			trace1("parsed...", cmd.fullstring());

			if(_nest.size()==depth){ untested();
				// past endif
				break;
			}else if(_nest.top()==0){ untested();
				// disabled branch
				find_endif(cmd);
				_nest.pop();
				break;
			}else{ untested();
			}
		}

		if(dummy){ untested();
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
	CMD_VPP_ELSE() : CMD(){ untested();
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope) { untested();
		if(!p_if._nest.size()){ untested();
			cmd.warn(bDANGER, 0, "bogus else");
		}else if(!p_if._nest.top()){ untested();
			cmd.warn(bDANGER, 0, "no else allowed here");
		}else{ untested();
			p_if._nest.top()=false;
		}
	}
} p_else;
DISPATCHER<CMD>::INSTALL d_else(&command_dispatcher, "`else", &p_else);
/*--------------------------------------------------------------------------*/
class CMD_VPP_ENDIF : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope) { untested();
		trace2("endif", cmd.fullstring(), p_if._nest.size());
		if(p_if._nest.size()){ untested();
			p_if._nest.pop();
		}else{ untested();
			cmd.warn(bDANGER, 0, "unmatched endif");
		}
	}
} p_endif;
DISPATCHER<CMD>::INSTALL d_endif(&command_dispatcher, "`endif", &p_endif);
/*--------------------------------------------------------------------------*/
class CMD_VPP_DEFINE : public CMD {
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{ untested();
		std::string what;
		cmd >> what;
		trace2("def", cmd.fullstring(), what);
		_defs[what];
	}
	bool defined(std::string const& what) const{ untested();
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
	CMD_VPP_IFDEF() : CMD(){ untested();
	}
public:
	void do_it(CS& cmd, CARD_LIST* Scope)
	{ untested();
		std::string what;
		cmd >> what;
		if (p_define.defined(what)){ untested();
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
