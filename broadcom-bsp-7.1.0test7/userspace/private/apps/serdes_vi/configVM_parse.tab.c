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

/* Bison implementation for Yacc-like parsers in C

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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30704

/* Bison version string.  */
#define YYBISON_VERSION "3.7.4"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 2

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "configVM_parse.y"


#include "configVM.h"
#include "symTable.h"

// YYINITDEPTH is the number of YYSTYPE placeholders allocated at the beginning
// of execution. This storage comes from the stack. More stack will bee allocated
// automatically using YYSTACK_ALLOC and YYSTACK_RELOCATE if needed. We typically
// need a depth of less than 15
#define YYINITDEPTH 15 
#undef YYSTACK_USE_ALLOCA

#include "configVM_parse.tab.h"
#include "configVM_parse.yy.h"

// Override malloc and free to use ours in portHW.c See also, flex input file.
#define malloc(A) yyalloc((A),NULL)
#define free(A) yyfree((A),NULL)

void  yyerror (YYLTYPE *locp,machineState *vm, void *scanner, char const *s);

#define cInstr configVM->currentInstr
#define operandA configVM->currentInstr.opA
#define operandB configVM->currentInstr.opB

 static uint32_t stringToInt(const char *nptr)
 {
     long c = strtol(nptr,NULL,0);
     if (c > 0) {
         uint32_t r=strtoul(nptr,NULL,0);
         return(r);
     }
     return((uint32_t)c);
 }
    

#line 108 "configVM_parse.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "configVM_parse.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_OPCODE_MOV = 3,                 /* OPCODE_MOV  */
  YYSYMBOL_OPCODE_SLEEP = 4,               /* OPCODE_SLEEP  */
  YYSYMBOL_OPCODE_WAITBITS = 5,            /* OPCODE_WAITBITS  */
  YYSYMBOL_OPCODE_CMP = 6,                 /* OPCODE_CMP  */
  YYSYMBOL_OPCODE_JMP = 7,                 /* OPCODE_JMP  */
  YYSYMBOL_OPCODE_JMPN = 8,                /* OPCODE_JMPN  */
  YYSYMBOL_OPCODE_JMPEQ = 9,               /* OPCODE_JMPEQ  */
  YYSYMBOL_OPCODE_JMPO = 10,               /* OPCODE_JMPO  */
  YYSYMBOL_OPCODE_JSR = 11,                /* OPCODE_JSR  */
  YYSYMBOL_OPCODE_HALT = 12,               /* OPCODE_HALT  */
  YYSYMBOL_OPCODE_ISZ = 13,                /* OPCODE_ISZ  */
  YYSYMBOL_OPCODE_DSZ = 14,                /* OPCODE_DSZ  */
  YYSYMBOL_OPCODE_ADD = 15,                /* OPCODE_ADD  */
  YYSYMBOL_OPCODE_SUB = 16,                /* OPCODE_SUB  */
  YYSYMBOL_OPCODE_LSL = 17,                /* OPCODE_LSL  */
  YYSYMBOL_OPCODE_LSR = 18,                /* OPCODE_LSR  */
  YYSYMBOL_OPCODE_AND = 19,                /* OPCODE_AND  */
  YYSYMBOL_OPCODE_OR = 20,                 /* OPCODE_OR  */
  YYSYMBOL_OPCODE_INV = 21,                /* OPCODE_INV  */
  YYSYMBOL_OPCODE_XOR = 22,                /* OPCODE_XOR  */
  YYSYMBOL_OPCODE_JNE = 23,                /* OPCODE_JNE  */
  YYSYMBOL_OPCODE_JGT = 24,                /* OPCODE_JGT  */
  YYSYMBOL_OPCODE_JLT = 25,                /* OPCODE_JLT  */
  YYSYMBOL_OPCODE_RTS = 26,                /* OPCODE_RTS  */
  YYSYMBOL_OPCODE_STMO = 27,               /* OPCODE_STMO  */
  YYSYMBOL_OPCODE_JTMO = 28,               /* OPCODE_JTMO  */
  YYSYMBOL_OPCODE_SWPVM = 29,              /* OPCODE_SWPVM  */
  YYSYMBOL_OPCODE_SWPVS = 30,              /* OPCODE_SWPVS  */
  YYSYMBOL_OPCODE_TRAP = 31,               /* OPCODE_TRAP  */
  YYSYMBOL_OPCODE_SYNC = 32,               /* OPCODE_SYNC  */
  YYSYMBOL_OPCODE_OPTIMIZE = 33,           /* OPCODE_OPTIMIZE  */
  YYSYMBOL_LABEL = 34,                     /* LABEL  */
  YYSYMBOL_IDENT = 35,                     /* IDENT  */
  YYSYMBOL_REG = 36,                       /* REG  */
  YYSYMBOL_AT = 37,                        /* AT  */
  YYSYMBOL_OPENPAREN = 38,                 /* OPENPAREN  */
  YYSYMBOL_CLOSEPAREN = 39,                /* CLOSEPAREN  */
  YYSYMBOL_OPENCURLY = 40,                 /* OPENCURLY  */
  YYSYMBOL_CLOSECURLY = 41,                /* CLOSECURLY  */
  YYSYMBOL_INTEGER = 42,                   /* INTEGER  */
  YYSYMBOL_COMMA = 43,                     /* COMMA  */
  YYSYMBOL_SHIFTLEFT = 44,                 /* SHIFTLEFT  */
  YYSYMBOL_SHIFTRIGHT = 45,                /* SHIFTRIGHT  */
  YYSYMBOL_YYACCEPT = 46,                  /* $accept  */
  YYSYMBOL_operand = 47,                   /* operand  */
  YYSYMBOL_reg_op = 48,                    /* reg_op  */
  YYSYMBOL_immediate_op = 49,              /* immediate_op  */
  YYSYMBOL_indirect_ref = 50,              /* indirect_ref  */
  YYSYMBOL_instruction = 51,               /* instruction  */
  YYSYMBOL_instruction_0op = 52,           /* instruction_0op  */
  YYSYMBOL_instruction_1op = 53,           /* instruction_1op  */
  YYSYMBOL_instruction_2op = 54,           /* instruction_2op  */
  YYSYMBOL_instr_rts = 55,                 /* instr_rts  */
  YYSYMBOL_instr_sync = 56,                /* instr_sync  */
  YYSYMBOL_instr_sleep = 57,               /* instr_sleep  */
  YYSYMBOL_instr_halt = 58,                /* instr_halt  */
  YYSYMBOL_instr_stmo = 59,                /* instr_stmo  */
  YYSYMBOL_instr_inv = 60,                 /* instr_inv  */
  YYSYMBOL_instr_jmp = 61,                 /* instr_jmp  */
  YYSYMBOL_instr_waitbits = 62,            /* instr_waitbits  */
  YYSYMBOL_instr_mov = 63,                 /* instr_mov  */
  YYSYMBOL_instr_swpvm = 64,               /* instr_swpvm  */
  YYSYMBOL_instr_swpvs = 65,               /* instr_swpvs  */
  YYSYMBOL_instr_trap = 66,                /* instr_trap  */
  YYSYMBOL_instr_optimize = 67,            /* instr_optimize  */
  YYSYMBOL_instr_cmp = 68,                 /* instr_cmp  */
  YYSYMBOL_instr_add = 69,                 /* instr_add  */
  YYSYMBOL_instr_sub = 70,                 /* instr_sub  */
  YYSYMBOL_instr_lsl = 71,                 /* instr_lsl  */
  YYSYMBOL_instr_lsr = 72,                 /* instr_lsr  */
  YYSYMBOL_instr_and = 73,                 /* instr_and  */
  YYSYMBOL_instr_or = 74,                  /* instr_or  */
  YYSYMBOL_instr_xor = 75                  /* instr_xor  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_uint8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YYUSE(E) ((void) (E))
#else
# define YYUSE(E) /* empty */
#endif

#if defined __GNUC__ && ! defined __ICC && 407 <= __GNUC__ * 100 + __GNUC_MINOR__
/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                            \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  97
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   117

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  46
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  30
/* YYNRULES -- Number of rules.  */
#define YYNRULES  73
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  137

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   300


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45
};

#if YYDEBUG
  /* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   102,   102,   103,   104,   107,   121,   132,   144,   158,
     172,   184,   196,   210,   221,   238,   239,   240,   241,   248,
     252,   253,   258,   259,   260,   261,   262,   263,   264,   265,
     266,   270,   271,   272,   273,   274,   275,   276,   277,   278,
     279,   283,   286,   290,   295,   299,   302,   306,   310,   314,
     318,   322,   326,   330,   334,   338,   343,   348,   355,   359,
     363,   364,   368,   369,   373,   377,   381,   384,   387,   390,
     393,   396,   399,   402
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "OPCODE_MOV",
  "OPCODE_SLEEP", "OPCODE_WAITBITS", "OPCODE_CMP", "OPCODE_JMP",
  "OPCODE_JMPN", "OPCODE_JMPEQ", "OPCODE_JMPO", "OPCODE_JSR",
  "OPCODE_HALT", "OPCODE_ISZ", "OPCODE_DSZ", "OPCODE_ADD", "OPCODE_SUB",
  "OPCODE_LSL", "OPCODE_LSR", "OPCODE_AND", "OPCODE_OR", "OPCODE_INV",
  "OPCODE_XOR", "OPCODE_JNE", "OPCODE_JGT", "OPCODE_JLT", "OPCODE_RTS",
  "OPCODE_STMO", "OPCODE_JTMO", "OPCODE_SWPVM", "OPCODE_SWPVS",
  "OPCODE_TRAP", "OPCODE_SYNC", "OPCODE_OPTIMIZE", "LABEL", "IDENT", "REG",
  "AT", "OPENPAREN", "CLOSEPAREN", "OPENCURLY", "CLOSECURLY", "INTEGER",
  "COMMA", "SHIFTLEFT", "SHIFTRIGHT", "$accept", "operand", "reg_op",
  "immediate_op", "indirect_ref", "instruction", "instruction_0op",
  "instruction_1op", "instruction_2op", "instr_rts", "instr_sync",
  "instr_sleep", "instr_halt", "instr_stmo", "instr_inv", "instr_jmp",
  "instr_waitbits", "instr_mov", "instr_swpvm", "instr_swpvs",
  "instr_trap", "instr_optimize", "instr_cmp", "instr_add", "instr_sub",
  "instr_lsl", "instr_lsr", "instr_and", "instr_or", "instr_xor", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#ifdef YYPRINT
/* YYTOKNUM[NUM] -- (External) token number corresponding to the
   (internal) symbol number NUM (which must be that of a token).  */
static const yytype_int16 yytoknum[] =
{
       0,   256,   257,   258,   259,   260,   261,   262,   263,   264,
     265,   266,   267,   268,   269,   270,   271,   272,   273,   274,
     275,   276,   277,   278,   279,   280,   281,   282,   283,   284,
     285,   286,   287,   288,   289,   290,   291,   292,   293,   294,
     295,   296,   297,   298,   299,   300
};
#endif

#define YYPACT_NINF (-34)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

  /* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
     STATE-NUM.  */
static const yytype_int8 yypact[] =
{
      27,   -32,   -32,   -32,   -32,   -26,    30,    31,    33,    34,
     -32,    35,    37,   -32,   -32,   -32,   -32,   -32,   -32,   -32,
     -32,    39,    40,    41,   -34,   -32,    42,   -16,   -16,   -32,
     -34,   -32,    27,    70,   -34,   -34,   -34,   -34,   -34,   -34,
     -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,
     -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,
      43,    32,    44,   -34,   -34,   -34,   -34,    45,    46,   -34,
     -34,   -34,   -34,   -34,   -34,   -34,   -34,    47,    48,    49,
      50,    51,    52,   -34,    53,   -34,   -34,   -34,   -34,   -34,
     -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -14,    38,
     -32,   -32,   -32,   -32,   -32,   -32,   -32,   -32,   -32,   -32,
      58,    69,   -33,    68,   -34,   -34,   -34,   -34,   -34,   -34,
     -34,   -34,   -34,   -34,   -34,   -34,   -34,    71,    66,    73,
      74,    23,   -34,   -34,    75,    72,   -34
};

  /* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
     Performed when YYTABLE does not specify something else to do.  Zero
     means the default is an error.  */
static const yytype_int8 yydefact[] =
{
      19,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    41,     0,     0,     0,     0,     0,
      42,     0,    19,     0,    15,    16,    17,    20,    21,    22,
      23,    25,    26,    24,    40,    31,    27,    28,    29,    30,
      32,    33,    34,    35,    36,    37,    38,    39,     9,     5,
       0,     6,     0,     2,     3,     4,    43,     0,     0,    47,
      48,    49,    50,    54,    44,    55,    56,     0,     0,     0,
       0,     0,     0,    46,     0,    51,    52,    53,    45,    57,
      60,    61,    62,    63,    64,    65,    18,     1,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    59,    58,    66,    67,    68,    69,
      70,    71,    72,    73,    14,    13,    10,     0,     7,     0,
       0,     0,     8,    11,     0,     0,    12
};

  /* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -34,    -2,    -3,    36,   -34,    54,   -34,   -34,   -34,   -34,
     -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,
     -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34,   -34
};

  /* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
      -1,    62,    63,    64,    65,    33,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,    56,    57
};

  /* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
     positive, shift that token.  If negative, reduce the rule whose
     number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_uint8 yytable[] =
{
      66,    67,    68,    58,    59,    60,   126,   127,    74,    69,
      61,    77,    78,    79,    80,    81,    82,    83,    84,    58,
      59,   110,   111,    88,    90,    92,    61,    94,   112,    95,
       1,     2,     3,     4,     5,     6,     7,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,   133,    91,    93,    70,    71,   134,    72,    73,
      97,    75,    99,    76,    85,    86,    87,    89,     0,     0,
     113,    98,     0,     0,     0,     0,    96,   100,   101,   102,
     103,   104,   105,   106,   107,   108,   109,   124,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   125,   128,
     130,   136,     0,   129,   131,     0,   132,   135
};

static const yytype_int8 yycheck[] =
{
       2,     3,     4,    35,    36,    37,    39,    40,    10,    35,
      42,    13,    14,    15,    16,    17,    18,    19,    20,    35,
      36,    35,    36,    25,    27,    28,    42,    29,    42,    31,
       3,     4,     5,     6,     7,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    39,    27,    28,    35,    35,    44,    35,    35,
       0,    36,    40,    36,    35,    35,    35,    35,    -1,    -1,
      42,    38,    -1,    -1,    -1,    -1,    32,    43,    43,    43,
      43,    43,    43,    43,    43,    43,    43,    39,   100,   101,
     102,   103,   104,   105,   106,   107,   108,   109,    39,    41,
      44,    39,    -1,    42,    41,    -1,    42,    42
};

  /* YYSTOS[STATE-NUM] -- The (internal number of the) accessing
     symbol of state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    51,    52,    53,    54,    55,    56,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    35,    36,
      37,    42,    47,    48,    49,    50,    47,    47,    47,    35,
      35,    35,    35,    35,    47,    36,    36,    47,    47,    47,
      47,    47,    47,    47,    47,    35,    35,    35,    47,    35,
      48,    49,    48,    49,    47,    47,    51,     0,    38,    40,
      43,    43,    43,    43,    43,    43,    43,    43,    43,    43,
      35,    36,    42,    42,    47,    47,    47,    47,    47,    47,
      47,    47,    47,    47,    39,    39,    39,    40,    41,    42,
      44,    41,    42,    39,    44,    42,    39
};

  /* YYR1[YYN] -- Symbol number of symbol that rule YYN derives.  */
static const yytype_int8 yyr1[] =
{
       0,    46,    47,    47,    47,    48,    49,    49,    49,    49,
      50,    50,    50,    50,    50,    51,    51,    51,    51,    51,
      52,    52,    53,    53,    53,    53,    53,    53,    53,    53,
      53,    54,    54,    54,    54,    54,    54,    54,    54,    54,
      54,    55,    56,    57,    58,    59,    60,    61,    61,    61,
      61,    61,    61,    61,    61,    61,    61,    61,    62,    63,
      64,    64,    65,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    75
};

  /* YYR2[YYN] -- Number of symbols on the right hand side of rule YYN.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     1,     1,     1,     1,     4,     6,     1,
       4,     7,     9,     4,     4,     1,     1,     1,     2,     0,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     4,     4,
       2,     2,     2,     2,     2,     2,     4,     4,     4,     4,
       4,     4,     4,     4
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (&yylloc, configVM, scanner, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)


/* YY_LOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YY_LOCATION_PRINT
#  if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
 }

#   define YY_LOCATION_PRINT(File, Loc)          \
  yy_location_print_ (File, &(Loc))

#  else
#   define YY_LOCATION_PRINT(File, Loc) ((void) 0)
#  endif
# endif /* !defined YY_LOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location, configVM, scanner); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp, machineState *configVM, void *scanner)
{
  FILE *yyoutput = yyo;
  YYUSE (yyoutput);
  YYUSE (yylocationp);
  YYUSE (configVM);
  YYUSE (scanner);
  if (!yyvaluep)
    return;
# ifdef YYPRINT
  if (yykind < YYNTOKENS)
    YYPRINT (yyo, yytoknum[yykind], *yyvaluep);
# endif
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YYUSE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp, machineState *configVM, void *scanner)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YY_LOCATION_PRINT (yyo, *yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp, configVM, scanner);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
                 int yyrule, machineState *configVM, void *scanner)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]), configVM, scanner);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule, configVM, scanner); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp, machineState *configVM, void *scanner)
{
  YYUSE (yyvaluep);
  YYUSE (yylocationp);
  YYUSE (configVM);
  YYUSE (scanner);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YYUSE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}






/*----------.
| yyparse.  |
`----------*/

int
yyparse (machineState *configVM, void *scanner)
{
/* Lookahead token kind.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

/* Location data for the lookahead symbol.  */
static YYLTYPE yyloc_default
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
YYLTYPE yylloc = yyloc_default;

    /* Number of syntax errors so far.  */
    int yynerrs = 0;

    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */
  yylsp[0] = yylloc;
  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    goto yyexhaustedlab;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        goto yyexhaustedlab;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          goto yyexhaustedlab;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */

  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex (&yylval, &yylloc, scanner);
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      yyerror_range[1] = yylloc;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END
  *++yylsp = yylloc;

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 5: /* reg_op: REG  */
#line 107 "configVM_parse.y"
                    {
                     Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                theOp->opmode=OprMode_SR;
                theOp->opvalue.value=(yyvsp[0].val);
                theOp->opvalue.has_mask=false;
                if (cInstr.has_opA)  {
                    cInstr.has_opB = true;
                } else {
                    cInstr.has_opA = true;
                }
                }
#line 1380 "configVM_parse.tab.c"
    break;

  case 6: /* immediate_op: INTEGER  */
#line 121 "configVM_parse.y"
                         {
                     Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                theOp->opmode=OprMode_I;
                theOp->opvalue.value=stringToInt((yyvsp[0].str));
                theOp->opvalue.has_mask=false;
                if (cInstr.has_opA)  {
                    cInstr.has_opB = true;
                } else {
                    cInstr.has_opA = true;
                }
                }
#line 1396 "configVM_parse.tab.c"
    break;

  case 7: /* immediate_op: INTEGER OPENCURLY INTEGER CLOSECURLY  */
#line 132 "configVM_parse.y"
                                                     {
                     Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                theOp->opmode=OprMode_I;
                theOp->opvalue.value=stringToInt((yyvsp[-3].str));
                theOp->opvalue.has_mask=true;
                theOp->opvalue.mask=stringToInt((yyvsp[-1].str));
                if (cInstr.has_opA)  {
                    cInstr.has_opB = true;
                } else {
                    cInstr.has_opA = true;
                }
                }
#line 1413 "configVM_parse.tab.c"
    break;

  case 8: /* immediate_op: INTEGER OPENCURLY INTEGER CLOSECURLY SHIFTLEFT INTEGER  */
#line 144 "configVM_parse.y"
                                                                       {
                     Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                theOp->opmode=OprMode_I;
                theOp->opvalue.value=stringToInt((yyvsp[-5].str));
                theOp->opvalue.has_mask=true;
                theOp->opvalue.mask=stringToInt((yyvsp[-3].str));
                theOp->opvalue.shift_dir=ShiftDir_Left;
                theOp->opvalue.shift_cnt=stringToInt((yyvsp[0].str));
                if (cInstr.has_opA)  {
                    cInstr.has_opB = true;
                } else {
                    cInstr.has_opA = true;
                }
                }
#line 1432 "configVM_parse.tab.c"
    break;

  case 9: /* immediate_op: IDENT  */
#line 158 "configVM_parse.y"
                      {
                 Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                   theOp->opmode=OprMode_I;
                   theOp->opvalue.is_ident=true;
                   strncpy(theOp->opvalue.ident,(yyvsp[0].str),MAXIDENTSIZE);
                   if (cInstr.has_opA)  {
                       cInstr.has_opB = true;
                   } else {
                       cInstr.has_opA = true;
                   }
                }
#line 1448 "configVM_parse.tab.c"
    break;

  case 10: /* indirect_ref: AT OPENPAREN INTEGER CLOSEPAREN  */
#line 172 "configVM_parse.y"
                                                 {
                     Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                theOp->opmode=OprMode_M;
                theOp->opvalue.value=stringToInt((yyvsp[-1].str));
                theOp->opvalue.has_mask=false;
                if (cInstr.has_opA)  {
                    cInstr.has_opB = true;
                } else {
                    cInstr.has_opA = true;
                }
                }
#line 1464 "configVM_parse.tab.c"
    break;

  case 11: /* indirect_ref: AT OPENPAREN INTEGER OPENCURLY INTEGER CLOSECURLY CLOSEPAREN  */
#line 184 "configVM_parse.y"
                                                                              {
                     Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                theOp->opmode=OprMode_M;
                theOp->opvalue.value=stringToInt((yyvsp[-4].str));
                theOp->opvalue.has_mask=true;
                theOp->opvalue.mask=stringToInt((yyvsp[-2].str));
                if (cInstr.has_opA)  {
                    cInstr.has_opB = true;
                } else {
                    cInstr.has_opA = true;
                }
                }
#line 1481 "configVM_parse.tab.c"
    break;

  case 12: /* indirect_ref: AT OPENPAREN INTEGER OPENCURLY INTEGER CLOSECURLY SHIFTLEFT INTEGER CLOSEPAREN  */
#line 196 "configVM_parse.y"
                                                                                                {
                     Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                theOp->opmode=OprMode_M;
                theOp->opvalue.value=stringToInt((yyvsp[-6].str));
                theOp->opvalue.has_mask=true;
                theOp->opvalue.mask=stringToInt((yyvsp[-4].str));
                theOp->opvalue.shift_dir=ShiftDir_Left;
                theOp->opvalue.shift_cnt=stringToInt((yyvsp[-1].str));
                if (cInstr.has_opA)  {
                    cInstr.has_opB = true;
                } else {
                    cInstr.has_opA = true;
                }
                }
#line 1500 "configVM_parse.tab.c"
    break;

  case 13: /* indirect_ref: AT OPENPAREN REG CLOSEPAREN  */
#line 210 "configVM_parse.y"
                                            {
                  Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                  theOp->opmode=OprMode_IR;
                  theOp->opvalue.value=(yyvsp[-1].val);
                  theOp->opvalue.has_mask=false;
                  if (cInstr.has_opA)  {
                      cInstr.has_opB = true;
                  } else {
                      cInstr.has_opA = true;
                  }
                }
#line 1516 "configVM_parse.tab.c"
    break;

  case 14: /* indirect_ref: AT OPENPAREN IDENT CLOSEPAREN  */
#line 221 "configVM_parse.y"
                                              {
                  Operand *theOp =  (cInstr.has_opA) ? &(cInstr.opB) : &(cInstr.opA);
                  theOp->opmode=OprMode_M;
                  theOp->opvalue.is_ident=true;
                  strncpy(theOp->opvalue.ident,(yyvsp[-1].str),MAXIDENTSIZE);
                  if (cInstr.has_opA)  {
                      cInstr.has_opB = true;
                  } else {
                      cInstr.has_opA = true;
                  }
                }
#line 1532 "configVM_parse.tab.c"
    break;

  case 18: /* instruction: LABEL instruction  */
#line 241 "configVM_parse.y"
                                   {
                    Value val;
                    val.bufptr = configVM->curbuf;
                    stabSet((yyvsp[-1].str), configVM, &val);
                    cInstr.has_label=true;
                    strncpy(cInstr.label,(yyvsp[-1].str),MAXLABELSIZE);
                }
#line 1544 "configVM_parse.tab.c"
    break;

  case 19: /* instruction: %empty  */
#line 248 "configVM_parse.y"
                       {}
#line 1550 "configVM_parse.tab.c"
    break;

  case 41: /* instr_rts: OPCODE_RTS  */
#line 283 "configVM_parse.y"
                           { cInstr.opcode = Opcode_RTS; }
#line 1556 "configVM_parse.tab.c"
    break;

  case 42: /* instr_sync: OPCODE_SYNC  */
#line 286 "configVM_parse.y"
                            { cInstr.opcode = Opcode_SYNC; }
#line 1562 "configVM_parse.tab.c"
    break;

  case 43: /* instr_sleep: OPCODE_SLEEP operand  */
#line 290 "configVM_parse.y"
                                     { cInstr.opcode = Opcode_SLEEP; }
#line 1568 "configVM_parse.tab.c"
    break;

  case 44: /* instr_halt: OPCODE_HALT operand  */
#line 295 "configVM_parse.y"
                                    { cInstr.opcode = Opcode_HALT; }
#line 1574 "configVM_parse.tab.c"
    break;

  case 45: /* instr_stmo: OPCODE_STMO operand  */
#line 299 "configVM_parse.y"
                                    { cInstr.opcode = Opcode_STMO; }
#line 1580 "configVM_parse.tab.c"
    break;

  case 46: /* instr_inv: OPCODE_INV operand  */
#line 302 "configVM_parse.y"
                                   { cInstr.opcode = Opcode_INV; }
#line 1586 "configVM_parse.tab.c"
    break;

  case 47: /* instr_jmp: OPCODE_JMP IDENT  */
#line 306 "configVM_parse.y"
                                 { cInstr.opcode = Opcode_JMP;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1595 "configVM_parse.tab.c"
    break;

  case 48: /* instr_jmp: OPCODE_JMPN IDENT  */
#line 310 "configVM_parse.y"
                                  { cInstr.opcode = Opcode_JMPN;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1604 "configVM_parse.tab.c"
    break;

  case 49: /* instr_jmp: OPCODE_JMPEQ IDENT  */
#line 314 "configVM_parse.y"
                                   { cInstr.opcode = Opcode_JMPEQ;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1613 "configVM_parse.tab.c"
    break;

  case 50: /* instr_jmp: OPCODE_JMPO IDENT  */
#line 318 "configVM_parse.y"
                                  { cInstr.opcode = Opcode_JMPO;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1622 "configVM_parse.tab.c"
    break;

  case 51: /* instr_jmp: OPCODE_JNE IDENT  */
#line 322 "configVM_parse.y"
                                 { cInstr.opcode = Opcode_JNE;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1631 "configVM_parse.tab.c"
    break;

  case 52: /* instr_jmp: OPCODE_JGT IDENT  */
#line 326 "configVM_parse.y"
                                 { cInstr.opcode = Opcode_JGT;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1640 "configVM_parse.tab.c"
    break;

  case 53: /* instr_jmp: OPCODE_JLT IDENT  */
#line 330 "configVM_parse.y"
                                 { cInstr.opcode = Opcode_JLT;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1649 "configVM_parse.tab.c"
    break;

  case 54: /* instr_jmp: OPCODE_JSR IDENT  */
#line 334 "configVM_parse.y"
                                 { cInstr.opcode = Opcode_JSR;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1658 "configVM_parse.tab.c"
    break;

  case 55: /* instr_jmp: OPCODE_ISZ REG  */
#line 338 "configVM_parse.y"
                               { cInstr.opcode = Opcode_ISZ;
                  cInstr.has_opA=true;
                  operandA.opmode=OprMode_SR;
                  operandA.opvalue.value=(yyvsp[0].val);
                  }
#line 1668 "configVM_parse.tab.c"
    break;

  case 56: /* instr_jmp: OPCODE_DSZ REG  */
#line 343 "configVM_parse.y"
                               { cInstr.opcode = Opcode_DSZ;
                  cInstr.has_opA=true;
                  operandA.opmode=OprMode_SR;
                  operandA.opvalue.value=(yyvsp[0].val);
                  }
#line 1678 "configVM_parse.tab.c"
    break;

  case 57: /* instr_jmp: OPCODE_JTMO IDENT  */
#line 348 "configVM_parse.y"
                                  { cInstr.opcode = Opcode_JTMO;
                  strncpy(operandA.label,(yyvsp[0].str),MAXLABELSIZE);
                  operandA.opmode=OprMode_L;
                  cInstr.has_opA=true; }
#line 1687 "configVM_parse.tab.c"
    break;

  case 58: /* instr_waitbits: OPCODE_WAITBITS operand COMMA operand  */
#line 355 "configVM_parse.y"
                                                      { cInstr.opcode = Opcode_WAITBITS; }
#line 1693 "configVM_parse.tab.c"
    break;

  case 59: /* instr_mov: OPCODE_MOV operand COMMA operand  */
#line 359 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_MOV; }
#line 1699 "configVM_parse.tab.c"
    break;

  case 60: /* instr_swpvm: OPCODE_SWPVM reg_op  */
#line 363 "configVM_parse.y"
                                    { cInstr.opcode = Opcode_SWPVM; }
#line 1705 "configVM_parse.tab.c"
    break;

  case 61: /* instr_swpvm: OPCODE_SWPVM immediate_op  */
#line 364 "configVM_parse.y"
                                          { cInstr.opcode = Opcode_SWPVM; }
#line 1711 "configVM_parse.tab.c"
    break;

  case 62: /* instr_swpvs: OPCODE_SWPVS reg_op  */
#line 368 "configVM_parse.y"
                                    { cInstr.opcode = Opcode_SWPVS; }
#line 1717 "configVM_parse.tab.c"
    break;

  case 63: /* instr_swpvs: OPCODE_SWPVS immediate_op  */
#line 369 "configVM_parse.y"
                                          { cInstr.opcode = Opcode_SWPVS; }
#line 1723 "configVM_parse.tab.c"
    break;

  case 64: /* instr_trap: OPCODE_TRAP operand  */
#line 373 "configVM_parse.y"
                                    { cInstr.opcode = Opcode_TRAP; }
#line 1729 "configVM_parse.tab.c"
    break;

  case 65: /* instr_optimize: OPCODE_OPTIMIZE operand  */
#line 377 "configVM_parse.y"
                                        { cInstr.opcode = Opcode_OPTIMIZE; }
#line 1735 "configVM_parse.tab.c"
    break;

  case 66: /* instr_cmp: OPCODE_CMP operand COMMA operand  */
#line 381 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_CMP; }
#line 1741 "configVM_parse.tab.c"
    break;

  case 67: /* instr_add: OPCODE_ADD operand COMMA operand  */
#line 384 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_ADD; }
#line 1747 "configVM_parse.tab.c"
    break;

  case 68: /* instr_sub: OPCODE_SUB operand COMMA operand  */
#line 387 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_SUB; }
#line 1753 "configVM_parse.tab.c"
    break;

  case 69: /* instr_lsl: OPCODE_LSL operand COMMA operand  */
#line 390 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_LSL; }
#line 1759 "configVM_parse.tab.c"
    break;

  case 70: /* instr_lsr: OPCODE_LSR operand COMMA operand  */
#line 393 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_LSR; }
#line 1765 "configVM_parse.tab.c"
    break;

  case 71: /* instr_and: OPCODE_AND operand COMMA operand  */
#line 396 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_AND; }
#line 1771 "configVM_parse.tab.c"
    break;

  case 72: /* instr_or: OPCODE_OR operand COMMA operand  */
#line 399 "configVM_parse.y"
                                                { cInstr.opcode = Opcode_OR; }
#line 1777 "configVM_parse.tab.c"
    break;

  case 73: /* instr_xor: OPCODE_XOR operand COMMA operand  */
#line 402 "configVM_parse.y"
                                                 { cInstr.opcode = Opcode_XOR; }
#line 1783 "configVM_parse.tab.c"
    break;


#line 1787 "configVM_parse.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;
  *++yylsp = yyloc;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (&yylloc, configVM, scanner, YY_("syntax error"));
    }

  yyerror_range[1] = yylloc;
  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, &yylloc, configVM, scanner);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp, configVM, scanner);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturn;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturn;


#if !defined yyoverflow
/*-------------------------------------------------.
| yyexhaustedlab -- memory exhaustion comes here.  |
`-------------------------------------------------*/
yyexhaustedlab:
  yyerror (&yylloc, configVM, scanner, YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturn;
#endif


/*-------------------------------------------------------.
| yyreturn -- parsing is finished, clean up and return.  |
`-------------------------------------------------------*/
yyreturn:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, &yylloc, configVM, scanner);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp, configVM, scanner);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

