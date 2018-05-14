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
 * top level module with readline
 */
#include <globals.h>
#include <u_prblst.h>
#include <u_sim_data.h>
#include <e_cardlist.h>
#include <u_lang.h>
#include <ap.h>
#include <patchlev.h>
#include <c_comand.h>
#include <declare.h>	/* plclose */
#ifdef HAVE_LIBREADLINE
# include <readline/readline.h>
# include <readline/history.h>
# include <fstream>
#endif
#include <libgen.h> // basename, dirname
#ifdef HAVE_CONFIG
# include "config.h"
#endif
/*--------------------------------------------------------------------------*/
#ifdef HAVE_LIBREADLINE
static bool use_readline=true;
#else
static bool use_readline=false;
#endif
/*--------------------------------------------------------------------------*/
extern std::string gnucap_includepath;
/*--------------------------------------------------------------------------*/
#if 1
CS& CS::operator=(const CS& p)
{untested();
  assert(&p != this);
  _name = p._name;
  _file = p._file;
  _cmd = p._cmd;
  _cnt = p._cnt;
  _ok = p._ok;
  _length = p._length;
  return *this;
}
#endif
/*--------------------------------------------------------------------------*/
struct JMP_BUF{
  sigjmp_buf p;
} env;
/*--------------------------------------------------------------------------*/
static void sign_on(void)
{ untested();
  IO::mstdout <<
    "Gnucap : The Gnu Circuit Analysis Package\n"
    "Never trust any version less than 1.0\n"
    "Copyright 1982-2017, Albert Davis\n"
    "Gnucap comes with ABSOLUTELY NO WARRANTY\n"
    "This is free software, and you are welcome\n"
    "to redistribute it under the terms of \n"
    "the GNU General Public License, version 3 or later.\n"
    "See the file \"COPYING\" for details.\n"
    "main version: " PATCHLEVEL "\n"
    "core-lib version: " << lib_version() << "\n";
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/
static void prepare_env()
{ untested();
  static const char* plugpath="PLUGPATH=" GNUCAP_PLUGPATH
                              "\0         (reserved space)                 ";

  std::string ldlpath = OS::getenv("LD_LIBRARY_PATH");
  if (ldlpath != "") {untested();
    ldlpath += ":";
  }else{ untested();
  }
  assert(strlen("PLUGPATH=") == 9);
  OS::setenv("GNUCAP_PLUGPATH", ldlpath + (plugpath+9), false);
}
/*--------------------------------------------------------------------------*/
static void read_startup_files(char *const* argv)
{ untested();
  { untested();
    // TODO: look in $HOME/.gnucap/config:/etc/gnucap/config
    std::string name = findfile(SYSTEMSTARTFILE, SYSTEMSTARTPATH, R_OK);
    if (name != "") {untested();
      CMD::command("include " + name, &CARD_LIST::card_list);
    }else{ untested();
      CMD::command(std::string("load " DEFAULT_PLUGINS), &CARD_LIST::card_list);

      command_dispatcher.uninstall("paramset");
      command_dispatcher.uninstall("module");
      command_dispatcher.uninstall("macromodule");
      command_dispatcher.uninstall("verilog");
      language_dispatcher.uninstall("verilog");

      CMD::command(std::string("load gncp/tab_completion.so"), &CARD_LIST::card_list);
      CMD::command(std::string("load gncp/c_include.so"), &CARD_LIST::card_list);
      CMD::command(std::string("load gncp/c_history.so"), &CARD_LIST::card_list);
      CMD::command(std::string("load gncp/c_vpp.so"), &CARD_LIST::card_list);
    }
    std::string gh = std::string(getenv("HOME")) + "/.gnucap_history";

    // TODO: use rc?
    CMD::command("history < " + gh, NULL);
    CMD::command("log >> " + gh, NULL);
  }
  { untested();
    // TODO: also scan parent directories
    std::string name = findfile(USERSTARTFILE, USERSTARTPATH, R_OK);
    if (name != "") {untested();
      CMD::command("`include " + name, &CARD_LIST::card_list);
    }else{ untested();
    }
  }
  //CMD::command("clear", &CARD_LIST::card_list);
  if (!OPT::language) { untested();
    OPT::language = language_dispatcher[DEFAULT_LANGUAGE];

    for(DISPATCHER<LANGUAGE>::const_iterator i=language_dispatcher.begin();
        !OPT::language && i!=language_dispatcher.end(); ++i) {untested();
      OPT::language = prechecked_cast<LANGUAGE*>(i->second);
    }
  }else{untested();
    // already have a language specified in a startup file
  }
  if (OPT::language) { untested();
    OPT::case_insensitive = OPT::language->case_insensitive();
    OPT::units            = OPT::language->units();
  }else{ untested();
    OPT::case_insensitive = false;
    OPT::units            = uSI;
  }
}
/*--------------------------------------------------------------------------*/
/* sig_abrt: trap asserts
*/
extern "C" {
  static void sig_abrt(SIGNALARGS)
  {untested();
    signal(SIGABRT,sig_abrt);
    static int count = 100;
    if (--count > 0 && ENV::run_mode != rBATCH) {untested();
      IO::error << '\n';
      siglongjmp(env.p,1);
    }else{untested();
      exit(1);
    }
  }
}
/*--------------------------------------------------------------------------*/
/* sig_int: what to do on receipt of interrupt signal (SIGINT)
 * cancel batch files, then back to command mode.
 * (actually, control-c trap)
 */
extern "C" {
  static void sig_int(SIGNALARGS)
  {itested();
    signal(SIGINT,sig_int);
    if (ENV::run_mode == rBATCH) {untested();
      exit(1);
    }else{itested();
      IO::error << '\n';
      siglongjmp(env.p,1);
    }
  }
}
/*--------------------------------------------------------------------------*/
extern "C" {
  static void sig_fpe(SIGNALARGS)
  {untested();
    signal(SIGFPE,sig_fpe);
    error(bDANGER, "floating point error\n");
  }
}
/*--------------------------------------------------------------------------*/
static void setup_traps(void)
{ untested();
  signal(SIGFPE,sig_fpe);
  signal(SIGINT,sig_int);
  //signal(SIGABRT,sig_abrt);
}
/*--------------------------------------------------------------------------*/
static void process_cmd_line(int argc, char * const*argv)
{ untested();
  int opt;
  int nsecs, tfnd=0;
  CS cmd(CS::_STRING, "");

  nsecs = 0;
  try{ untested();
    while ((opt = getopt(argc, argv, "a:b:c:i:vI:D:U:")) != -1) { untested();
      switch (opt) { untested();
        case 'a': untested();
          CMD::command(std::string("attach ") + optarg, &CARD_LIST::card_list);
          break;
        case 'b': untested();
          incomplete();
          break;
        case 'c': untested();
          cmd = CS(CS::_STRING, optarg);
          CMD::cmdproc(cmd, &CARD_LIST::card_list);
          break;
        case 'v': untested();
          cmd = CS(CS::_STRING, "verilog");
          CMD::cmdproc(cmd, &CARD_LIST::card_list);
          break;
        case 'I': untested();
          CMD::command(std::string("`add_include ") + optarg, &CARD_LIST::card_list);
          break;
        case 'i':
          CMD::command(std::string("`include ") + optarg, &CARD_LIST::card_list);
          break;
        case 'D':
          CMD::command(std::string("`define ") + optarg, &CARD_LIST::card_list);
          break;
        case 'U':
          CMD::command(std::string("`undef ") + optarg, &CARD_LIST::card_list);
          break;
        default:
          printf("options (incomplete):\n"
                 " [-i] <filename>   interactive\n"
                 " -b <filename>     batchmode\n"
                 " -u                this usage summary\n"
                 " -b and -i are mutually exclusive. The last one set wins.\n"
                 );
          exit(1);
      }
    }
  }catch (Exception_Quit& e) { untested();
    throw;
  }catch (Exception& e) {itested();
    // abort command, continue loop
    error(bDANGER, e.message() + '\n');
  }

  trace2("optind", optind, argc);

  if (optind > argc) { untested();
    fprintf(stderr, "Expected argument after options\n");
    exit(EXIT_FAILURE);
  }else if(optind < argc){ untested();
    CMD::command(std::string("`include ") + argv[optind], &CARD_LIST::card_list);
  }

}
/*--------------------------------------------------------------------------*/
class MAIN{
public:
  explicit MAIN(){ untested();
  }
  ~MAIN(){ untested();
    plclose();
    outreset();

    CMD::command("clear", &CARD_LIST::card_list);
    assert(CARD_LIST::card_list.is_empty());
    CMD::command("detach_all", &CARD_LIST::card_list);
    CKT_BASE::_probe_lists = NULL;
    CKT_BASE::_sim = NULL;
  }

  int operator()(int argc, char *const*argv);
private:
  SIM_DATA _sim_data;
  PROBE_LISTS _probe_lists;
} main_;
/*--------------------------------------------------------------------------*/
int main(int argc, char *const* argv)
{ untested();
  return main_(argc, argv);
}
/*--------------------------------------------------------------------------*/
int MAIN::operator()(int argc, char *const* argv)
{ untested();
  prepare_env();
  CKT_BASE::_sim = &_sim_data;
  CKT_BASE::_probe_lists = &_probe_lists;
  try { untested();

    SET_RUN_MODE xx(rBATCH);
    sign_on();
    if (!sigsetjmp(env.p, true)) { untested();
      read_startup_files(argv);
      setup_traps();
      try { untested();
        process_cmd_line(argc, argv);
      }catch (Exception_Quit& e) { untested();
        throw;
      }catch (Exception& e) { untested();
        error(bDANGER, e.message() + '\n');
      }
    }else{untested();
      //CMD::command("quit", &CARD_LIST::card_list);
      return 0; // check?
    }

    { untested();
      SET_RUN_MODE xx(rINTERACTIVE);
      CS cmd(CS::_STDIN);
      for (;;) { untested();
        if (!sigsetjmp(env.p, true)) { untested();
          try { untested();
            if (OPT::language) { untested();
              OPT::language->parse_top_item(cmd, &CARD_LIST::card_list);
            }else{untested();
              CMD::cmdproc(cmd.get_line(I_PROMPT), &CARD_LIST::card_list);
            }
          }catch (Exception_End_Of_Input& e) { untested();
            error(bDANGER, e.message() + '\n');
            break;
          }catch (Exception& e) { untested();
            error(bDANGER, e.message() + '\n');
          }
        }else{ untested();
        }
      }
    }
  }catch (Exception_Quit&) { untested();
  }catch (Exception& e) {untested();
    error(bDANGER, e.message() + '\n');
    return 1;
  }
  return 0;
}
/*--------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------*/

// vim:ts=8:sw=2:et
