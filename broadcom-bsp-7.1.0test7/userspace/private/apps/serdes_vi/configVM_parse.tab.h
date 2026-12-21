/*
  <:copyright-BRCM:2021:proprietary:standard
  
     Copyright (c) 2021 Broadcom 
     All Rights Reserved
  
   This program is the proprietary software of Broadcom and/or its
   licensors, and may only be used, duplicated, modified or distributed pursuant
   to the terms and conditions of a separate, written license agreement executed
   between you and Broadcom (an "Authorized License").  Except as set forth in
   an Authorized License, Broadcom grants no license (express or implied), right
   to use, or waiver of any kind with respect to the Software, and Broadcom
   expressly reserves all rights in and to the Software and all intellectual
   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
  
   Except as expressly set forth in the Authorized License,
  
   1. This program, including its structure, sequence and organization,
      constitutes the valuable trade secrets of Broadcom, and you shall use
      all reasonable efforts to protect the confidentiality thereof, and to
      use this information only in connection with your use of Broadcom
      integrated circuit products.
  
   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
      PERFORMANCE OF THE SOFTWARE.
  
   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
      LIMITED REMEDY.
  :>
*/

/* A Bison parser, made by GNU Bison 3.7.4.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2020 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_YY_CONFIGVM_PARSE_TAB_H_INCLUDED
# define YY_YY_CONFIGVM_PARSE_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 1
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    OPCODE_MOV = 258,              /* OPCODE_MOV  */
    OPCODE_SLEEP = 259,            /* OPCODE_SLEEP  */
    OPCODE_WAITBITS = 260,         /* OPCODE_WAITBITS  */
    OPCODE_CMP = 261,              /* OPCODE_CMP  */
    OPCODE_JMP = 262,              /* OPCODE_JMP  */
    OPCODE_JMPN = 263,             /* OPCODE_JMPN  */
    OPCODE_JMPEQ = 264,            /* OPCODE_JMPEQ  */
    OPCODE_JMPO = 265,             /* OPCODE_JMPO  */
    OPCODE_JSR = 266,              /* OPCODE_JSR  */
    OPCODE_HALT = 267,             /* OPCODE_HALT  */
    OPCODE_ISZ = 268,              /* OPCODE_ISZ  */
    OPCODE_DSZ = 269,              /* OPCODE_DSZ  */
    OPCODE_ADD = 270,              /* OPCODE_ADD  */
    OPCODE_SUB = 271,              /* OPCODE_SUB  */
    OPCODE_LSL = 272,              /* OPCODE_LSL  */
    OPCODE_LSR = 273,              /* OPCODE_LSR  */
    OPCODE_AND = 274,              /* OPCODE_AND  */
    OPCODE_OR = 275,               /* OPCODE_OR  */
    OPCODE_INV = 276,              /* OPCODE_INV  */
    OPCODE_XOR = 277,              /* OPCODE_XOR  */
    OPCODE_JNE = 278,              /* OPCODE_JNE  */
    OPCODE_JGT = 279,              /* OPCODE_JGT  */
    OPCODE_JLT = 280,              /* OPCODE_JLT  */
    OPCODE_RTS = 281,              /* OPCODE_RTS  */
    OPCODE_STMO = 282,             /* OPCODE_STMO  */
    OPCODE_JTMO = 283,             /* OPCODE_JTMO  */
    OPCODE_SWPVM = 284,            /* OPCODE_SWPVM  */
    OPCODE_SWPVS = 285,            /* OPCODE_SWPVS  */
    OPCODE_TRAP = 286,             /* OPCODE_TRAP  */
    OPCODE_SYNC = 287,             /* OPCODE_SYNC  */
    OPCODE_OPTIMIZE = 288,         /* OPCODE_OPTIMIZE  */
    LABEL = 289,                   /* LABEL  */
    IDENT = 290,                   /* IDENT  */
    REG = 291,                     /* REG  */
    AT = 292,                      /* AT  */
    OPENPAREN = 293,               /* OPENPAREN  */
    CLOSEPAREN = 294,              /* CLOSEPAREN  */
    OPENCURLY = 295,               /* OPENCURLY  */
    CLOSECURLY = 296,              /* CLOSECURLY  */
    INTEGER = 297,                 /* INTEGER  */
    COMMA = 298,                   /* COMMA  */
    SHIFTLEFT = 299,               /* SHIFTLEFT  */
    SHIFTRIGHT = 300               /* SHIFTRIGHT  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 38 "configVM_parse.y"

    long val;
    char str[128];
    

#line 115 "configVM_parse.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif

/* Location type.  */
#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE YYLTYPE;
struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
};
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif



int yyparse (machineState *configVM, void *scanner);

#endif /* !YY_YY_CONFIGVM_PARSE_TAB_H_INCLUDED  */
