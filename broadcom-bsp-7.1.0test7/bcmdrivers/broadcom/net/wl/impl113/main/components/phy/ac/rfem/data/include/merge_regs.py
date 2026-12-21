#!/projects/hnd_tools/python_brdtest/env/brdtest_python
#
# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>
"""
Merge 2+ register header files outputting a merged header.
"""

# This is a legacy Python 2.X script. Rather than risk destabilizing it many
# pylint warnings are disabled. NOTE: though it's a 2.x script the pylint
# disablings assume pylint 3.X. This is because our preco check uses 3.X.
# pylint: disable=arguments-differ
# pylint: disable=bad-option-value
# pylint: disable=consider-using-set-comprehension
# pylint: disable=global-statement
# pylint: disable=invalid-name
# pylint: disable=len-as-condition
# pylint: disable=missing-docstring
# pylint: disable=no-member
# pylint: disable=no-self-use
# pylint: disable=pointless-string-statement
# pylint: disable=redefined-outer-name
# pylint: disable=too-many-nested-blocks
# pylint: disable=undefined-loop-variable
# pylint: disable=unused-variable

# Standard python modules.
import argparse
import copy
import os
import re
import string
import sys

try:
    from collections import OrderedDict
except ImportError:
    sys.path.insert(0, 'tools')
    from compat.ordereddict import OrderedDict

from collections import Counter

# Local modules.
#sys.path.append('misc')
import cgen  # pylint: disable=import-error,wrong-import-position

# Global and must be updated for number of slices we support.
MAX_SLICES = 3
SLICE_PREFIX = 'SLICE'
REG_SEP = '_'


class CoreIdentifier(object):
    """
    Identify Radio register cores.

    In radio register files, register addresses are prefixed with core
    identifiers (e.g. RF0 or RFP0),
    but actual register field definitions are core invariant (prefix RF_). Here,
    we identify cores by their friendly name, prefix including core id and their
    core invariant prefix.
    This is to facilitate output of register symbols with a given core id.

    Example scenario
    ----------------

    Register address definitions:

    #define RF0_20695_REV_ID                         (0x0 | JTAG_20695_CR0)
    ..
    #define RF1_20695_REV_ID                         (0x0 | JTAG_20695_CR1)
    ..
    #define RF2_20695_REV_ID                         (0x0 | JTAG_20695_CR2)
    ..
    #define RF3_20695_REV_ID                         (0x0 | JTAG_20695_CR3)

    Register definitions (register field information):

    #define RF_20695_REV_ID_rev_id_MASK              0xff
    #define RF_20695_REV_ID_rev_id_SHIFT             0
    """
    def __init__(self, name, prefix, reg_prefix):
        # Friendly descriptor
        self.name = name
        # Prefix with core ID
        self.prefix = prefix
        # Core invariant prefix
        self.reg_prefix = reg_prefix
        self.numeric = r'\d+' in self.prefix

    def to_str(self, symbol, core_id):
        """
        Output the symbol with the given core prefix numeric id.

        Example:
         - Symbol: RF0_foo
         - Match RF0 using the regex prefix
         - Replace RF0 with RF{core_id}
         - Assumes this (self) core prefix will replace the substring prior to
           first underscore.
         NOTE: Assumes multiple cores will always by identified by integers
        """
        symbol = "".join([self.prefix] + symbol.split('_', 1)[1:])
        return symbol.replace(r'\d+', str(core_id))


class RegisterMapBuilder(object):
    """
    Parses a source header file that was generated via regdb.pl and builds a
    RegisterMap object.

    Input format is of type:

    #define X Y

    where X can be a standard C symbol or a macro:
    - REG_A
    - REG_A(core)

    and where Y can be any value.

    NOTE: Currently assumes that Y only extends to end of line. Multi-line
    #defines are not supported.

    An instance of this class is created for each file
    """

    pat = re.compile(r'#define\s+(?P<key>[a-zA-Z][^\s]*)\s+(?P<value>.+)')
    file_formats = [('radio', re.compile(r'rev(?P<rev>\d+)')),
                    ('phy', re.compile(r'regs_rev(?P<rev>\d+)'))]

    # Allow multiple cores for radio registers with prefix RF{num} or RFP{num}.
    # If PHY registers have multiple cores, another CoreIdentifier object
    # should be added here.
    core_ids = [CoreIdentifier(r'radio', r'RF\d+_', r'RF_'),
                CoreIdentifier(r'radio_afe', r'RFC\d+_', r'RF_'),
                CoreIdentifier(r'radio_rfm', r'RFM\d+_', r'RF_'),
                CoreIdentifier(r'radio_rf5g', r'RF5G\d+_', r'RF_'),
                CoreIdentifier(r'radio_rf2g', r'RF2G\d+_', r'RF_'),
                CoreIdentifier(r'radio_pll2g', r'RFP2G\d+_', r'RF_'),
                CoreIdentifier(r'radio_pll5g', r'RFP5G\d+_', r'RF_'),
                CoreIdentifier(r'radio_pll', r'RFP\d+_', r'RF_'),
                CoreIdentifier(r'radio_pll_bc', r'RFPX_', r'RF_'),
                CoreIdentifier(r'radio_bc', r'RFX_', r'RF_'),
                CoreIdentifier(r'radio_pll_0', r'RFP_', r'RF_')]

    def __init__(self, filename, reqfiles, non_register_regex=None):
        self.filename = filename
        self.reqfiles = reqfiles
        if non_register_regex is not None:
            non_register_regex = re.compile(non_register_regex)
        self.non_register_regex = non_register_regex
        self.defines = OrderedDict()
        self.symbols = OrderedDict()
        self.registers = set()
        self.req_registers = set()
        # Version is extracted from the filename.
        self._load_version()
        self._load()

    def _load(self):
        with open(self.filename) as f:
            for line in f:
                m = self.pat.match(line)
                if m:
                    key = m.group('key')
                    if self.non_register_regex:
                        n = self.non_register_regex.search(key)
                        if n:
                            self.defines[key] = m.group('value')
                    if key not in self.defines:
                        self.symbols[key] = m.group('value')
                else:
                    if r'define\s+RF' in line:
                        raise Exception('parse failed!! {0}'.format(line))

    def _load_version(self):
        version = None
        for f, p in RegisterMapBuilder.file_formats:
            m = p.search(self.filename)
            if m:
                version = m.group('rev')
                self.version = int(version)
                self.format = f
                break
        else:
            raise Exception('Unsupported register filename format %s' %
                            self.filename)

    def _split_name(self, name):
        parts = name.split('_')
        type_suffix = parts[-1]
        # This section builds a list of potential register names from the
        # parts list which is then searched for in the master symbols list. The
        # left over parts are then assumed to be the field name. Note well how
        # the MASK (type_suffix) is ignored in the example. eg,
        # >>> p
        # ['a', 'b', 'c', 'd', 'e', 'MASK']
        # >>> [p[0:i] for i in range(1, len(p))]
        # [['a'], ['a', 'b'], ['a', 'b', 'c'], ['a', 'b', 'c', 'd'],
        #  ['a', 'b', 'c', 'd', 'e']]
        # >>>
        # >>> ['_'.join(p[0:i]) for i in range(1, len(p))]
        # ['a', 'a_b', 'a_b_c', 'a_b_c_d', 'a_b_c_d_e']
        for register in \
                ('_'.join(parts[0:i]) for i in range(len(parts) - 1, 0, -1)):
            # Find the register that we belong to.
            if register in self.registers:
                fieldname = name[len(register) + 1:-(len(type_suffix) + 1)]
                break
        else:
            raise Exception('Cannot find register for field: {0}'.format(name))
        assert '_'.join([register, fieldname, type_suffix]) == name, \
            "{0} != {1}".format('_'.join([register, fieldname,
                                          type_suffix]), name)
        return register, fieldname, type_suffix

    def make(self, macro_args, always_add_macro):
        """
        Creates a RegisterMap from the parsed data and returns as
        (version, {defines}), (version, {registers}).
        """
        global max_cores
        # Group fields into register, fields mappings.
        register_builders = OrderedDict()

        for name, value in self.symbols.items():
            if name.endswith('_MASK'):
                if self.filename not in self.reqfiles:
                    value = 'INVALID_MASK'
                regname, fieldname, _ = self._split_name(name)
                register_builders[regname].add_mask(MaskSymbol(fieldname, name,
                                                               value))
            elif name.endswith('_SHIFT'):
                if self.filename not in self.reqfiles:
                    value = '0'
                regname, fieldname, _ = self._split_name(name)
                register_builders[regname].add_shift(ShiftSymbol(fieldname,
                                                                 name, value))
            else:
                # Assume register name.
                symbol = name

                # Check for multiple cores according to the symbol prefix and
                # core_ids list
                name, is_core, core_name = self._check_cores(name)

                # Handle multiple addresses for the same symbol and associate
                # address with a core.
                if name in self.registers:
                    register_builders[name].add_address(
                        AddressSymbol(name, symbol, value,
                                      core_name=core_name))
                else:
                    self.registers.add(name)
                    if self.filename not in self.reqfiles:
                        value = 'INVALID_ADDRESS'
                    address = AddressSymbol(name, symbol, value,
                                            core_name=core_name)
                    register_builders[name] = RegisterBuilder(address=address)

        registers = OrderedDict()
        for rb in register_builders.values():

            # Keep track of the number of cores
            # for each CoreIdentifier in core_ids
            for core in RegisterMapBuilder.core_ids:
                cnt = rb.reg.count_cores(core.name)
                if cnt > max_cores[core.name]:
                    max_cores[core.name] = cnt

            macro_reg = rb.make(macro_args, always_add_macro)

            # Key the register by the (core-invariant) name.
            registers[macro_reg.addresses[0].name] = macro_reg

        defines = OrderedDict()
        for name, value in self.defines.items():
            symbol = Symbol(name, name, value)
            defines[symbol] = symbol

        return (self.version, defines), (self.version, registers)

    def _check_cores(self, name):
        """
        Check whether the register prefix is indicative of being located in
        multiple cores.

        The function checks symbol compatibility with the CoreIdentifier objects
        in the core_ids list.
        """
        is_core = False
        core_name = None

        for core in RegisterMapBuilder.core_ids:
            if re.match(core.prefix, name):
                # Replace the core numeric prefix
                # with the core-invariant register prefix.
                # This is required because though the register (may)
                # have multiple addresses in cores, e.g (RF0_) the actual
                # register fields refer to a single register (RF_)
                name = re.sub(core.prefix, core.reg_prefix, name)
                is_core = True
                core_name = core.name
                return name, is_core, core_name

        return name, is_core, core_name


class Symbol(object):
    """
    Base class for Register symbols.
    """
    fake = False

    def __init__(self, name, symbol, value, core_name=None):
        self.name = name
        self.symbol = symbol
        self.value = value
        self.core_name = core_name

    def __hash__(self):
        """
        __hash__ & __eq__ make Symbol hashable on Symbol.name since the
        Address/Mask/Shift will be stored in their own dictionaries. Using
        Symbol.name will also make lookup possible when building version
        invalid registers.
        """
        return hash(self.name)

    def __eq__(self, rhs):
        """ See Symbol.__hash__ doc. """
        try:
            return self.name == rhs.name
        except AttributeError:
            return self.name == rhs

    @classmethod
    def make_invalid(cls, symbol):
        return cls(symbol.name, symbol.symbol, cls.invalid,
                   core_name=symbol.core_name)

    def make_fake(self):
        self.fake = True
        return self


class AddressSymbol(Symbol):
    """
    Class for Address symbol.
    """
    invalid = 'INVALID_ADDRESS'

    def __init__(self, name, symbol, value, core_name=None):
        Symbol.__init__(self, name, symbol, value, core_name=core_name)

    def __str__(self):
        return 'name={},symbol={},value={}'.format(self.name, self.symbol,
                                                   self.value)


class MaskSymbol(Symbol):
    """
    Class for Mask symbol.
    """
    invalid = 'INVALID_MASK'
    suffix = 'MASK'

    def __init__(self, name, symbol, mask, core_name=None):
        Symbol.__init__(self, name, symbol, mask, core_name=None)


class ShiftSymbol(Symbol):
    """
    Class for Shift symbol.
    """
    suffix = 'SHIFT'

    def __init__(self, name, symbol, shift, core_name=None):
        Symbol.__init__(self, name, symbol, shift, core_name=None)


class Register(object):
    """
    Class for a register definition (address, shift and mask).
    """

    def __init__(self, address, shifts=None, masks=None):
        # A register can have 1+ addresses and 0+ shifts/masks.
        self.addresses = list()
        self.addresses.append(address)
        # shifts = {symbol: ShiftSymbol()}
        if shifts is None:
            shifts = OrderedDict()
        self.shifts = shifts
        # masks = {symbol: MaskSymbol()}
        if masks is None:
            masks = OrderedDict()
        self.masks = masks

    @property
    def name(self):
        # Even if there are multiple addresses, they should all have the same
        # name.
        return self.addresses[0].name

    def __iter__(self):
        """
        Yields all the fields of the register in order:
            Address 1, ..., Address N, Shift, Mask, Shift, Mask, ..
        """
        for address in self.addresses:
            yield address
        assert len(self.shifts) == len(self.masks)
        for shift, mask in zip(self.shifts, self.masks):
            yield self.shifts[shift]
            yield self.masks[mask]

    def cpy_reg(self, reg):
        """ Copy reg value/shifts/masks(intersections) from another reg. """

        self.addresses = reg.addresses

        for key, shift_r in reg.shifts.iteritems():
            if key not in self.shifts:
                self.shifts[key] = shift_r
            else:
                for shift_s in self.shifts.itervalues():
                    if shift_r.name == shift_s.name:
                        shift_s.value = shift_r.value

        for key, mask_r in reg.masks.iteritems():
            if key not in self.masks:
                self.masks[key] = mask_r
            else:
                for mask_s in self.masks.itervalues():
                    if mask_r.name == mask_s.name:
                        mask_s.value = mask_r.value

    def count_cores(self, core_name):
        count = 0
        for addr in self.addresses:
            if addr.core_name == core_name:
                count += 1
        return count

    def get_cores(self, core):
        """
        Return a list of all defined cores for a register.
        """
        cores = []
        for addr in self.addresses:
            if addr.core_name == core.name:
                # Which core?
                # core.prefix = 'RF\\d+_' --> 'RF(\\d+)_'
                pattern = core.prefix.replace(r'\d+', r'(\d+)')
                match = re.match(pattern, addr.symbol)
                if match:
                    if len(match.groups()) > 0:
                        cores.append(int(match.group(1)))
                    else:
                        # For a non numeric prefix, we should only get 1 core.
                        assert not core.numeric
                        cores.append(0)
        return cores

    def extend_addresses(self, defined_cores, end_idx, core):
        """
        Insert new register addresses for cores that are not defined marking
        them as invalid
        """
        for i in range(end_idx):
            if i not in defined_cores:
                # Use the first address as a template
                new_addr = copy.copy(self.addresses[0]). \
                    make_invalid(self.addresses[0]).make_fake()
                new_addr.symbol = core.to_str(new_addr.symbol, i)
                # Update core name to current core name.
                new_addr.core_name = core.name
                self.addresses.insert(i, new_addr)


class RegisterBuilder(object):

    def __init__(self, address):
        self.reg = Register(address)

    def add_address(self, address):
        self.reg.addresses.append(address)

    def add_shift(self, shift):
        # Assert shift not in self.reg.shifts
        self.reg.shifts[shift] = shift

    def add_mask(self, mask):
        # Assert mask not in self.reg.masks
        self.reg.masks[mask] = mask

    def make(self, macro_args, always_add_macro):
        """ Makes a register, macroising the symbols if necessary. """
        # Verify we have everything for a valid register.
        assert set([k.name for k in self.reg.masks.keys()]) == \
            set([k.name for k in self.reg.shifts.keys()])

        def macroise(symbol, value_count=0):
            return '%s%s' % (symbol, macro_args
                             if always_add_macro or value_count > 1 else '')

        shifts = OrderedDict()
        for symbol, v in self.reg.shifts.items():
            macro_symbol = macroise(v.symbol)
            shift = ShiftSymbol(symbol.name, macro_symbol, v.value)
            shifts[shift] = shift
        masks = OrderedDict()
        for symbol, v in self.reg.masks.items():
            macro_symbol = macroise(v.symbol)
            # Macro-ising the masks has an extra step. Since the mask value
            # will most likely refer to the shift symbol, we look to see if
            # the field shift symbol has been macro-ised and macroise it in the
            # value.
            assert symbol in self.reg.masks
            # Verifies symbol is still correctly hashable.
            assert symbol.name in self.reg.masks
            assert symbol.name in shifts
            if shifts[symbol.name].symbol.endswith(macro_args):
                # Replace with macro-ised version.
                mask = re.sub(r'_SHIFT\b', '_SHIFT{0}'.format(macro_args),
                              v.value)
            else:
                # Symbol unchanged, use as is.
                mask = v.value
            masksymbol = MaskSymbol(symbol.name, macro_symbol, mask)
            masks[masksymbol] = masksymbol

        # Make and return the register.
        address = AddressSymbol(self.reg.addresses[0].name,
                                macroise(self.reg.addresses[0].symbol),
                                self.reg.addresses[0].value,
                                core_name=self.reg.addresses[0].core_name)
        retreg = Register(address, shifts=shifts, masks=masks)
        for i in range(1, len(self.reg.addresses)):
            retreg.addresses.append(
                AddressSymbol(self.reg.addresses[i].name,
                              macroise(self.reg.addresses[i].symbol),
                              self.reg.addresses[i].value,
                              core_name=self.reg.addresses[i].core_name))
        return retreg


class VersionedSymbol(OrderedDict):
    """VersionedSymbol is an ordered dict with mapping {version: symbol}"""
    @property
    def symbol(self):
        return self.values()[0].symbol

    def make_reduced_symbol(self, use_dont_cares=True):
        """
        Return new VersionedSymbol sorted over version and with consecutive same
        values removed.
        """
        global dont_care_values
        global req_rev_defined
        reduced = VersionedSymbol()
        lastvalue = None
        for version, symbol in sorted(self.items()):
            if symbol.value == lastvalue:
                continue
            if use_dont_cares and symbol.value in dont_care_values \
                    and not req_rev_defined:
                continue
            reduced[version] = symbol
            lastvalue = symbol.value
        return reduced


class ExtendedCheckingVersionedSymbol(VersionedSymbol):

    def make_reduced_symbol(self):
        """ Adds an extra check for version 1 higher than current max. """
        new_vers = [i for i in range(max(self.keys())) if i not in self]
        new_vers.append(max(self.keys()) + 1)
        newsym = copy.copy(self)
        template = self.values()[0]
        """
        Do not make the extra ver with invalid symbol to avoid extra ternary
        operator
        try:
            for v in new_vers:
                newsym[v] = template.make_invalid(template)
        except AttributeError:
            # make_invalid will fail for SHIFT symbols since they don't have an
            invalid mode.
            pass
        """
        return VersionedSymbol.make_reduced_symbol(newsym, use_dont_cares=False)


class VersionedRegister(Register):
    """
    VersionedRegister is the same as a regular register but the
    address/shifts/masks are stored as a version, value tuple.
    """

    def __init__(self, symbol, vsclass=VersionedSymbol, naddresses=1):
        self.symbol = symbol
        self.vsclass = vsclass
        Register.__init__(self, address=self.vsclass())
        for i in range(1, naddresses):
            self.addresses.append(self.vsclass())

    @property
    def name(self):
        minver = min(self.addresses[0].keys())
        return self.addresses[0][minver].name


class VersionedRegisterBuilder(object):

    def __init__(self, symbol, all_versions, vsclass, naddresses):
        self.all_versions = all_versions
        self.versioned_register = VersionedRegister(symbol, vsclass=vsclass,
                                                    naddresses=naddresses)
        self.naddresses = naddresses

    def adjust_naddresses(self, naddresses):
        if naddresses > self.naddresses:
            for i in range(naddresses - self.naddresses):
                self.versioned_register.addresses.append(
                    self.versioned_register.vsclass())
            self.naddresses = naddresses

    def set_register_at_version(self, reg, version):
        # Adds the registers shift/mask values to the master list.
        for i in range(len(reg.addresses)):
            self.versioned_register.addresses[i][version] = reg.addresses[i]
        # Set all versions with no register to invalid (this may be overwritten
        # later).
        for v in self.all_versions:
            for i in range(len(reg.addresses)):
                if v not in self.versioned_register.addresses[i]:
                    self.versioned_register.addresses[i][v] = \
                        AddressSymbol.make_invalid(reg.addresses[i])

        # Handle shifts
        for symbol, shift in reg.shifts.items():
            if symbol not in self.versioned_register.shifts:
                # {symbol: {version: shift}}
                self.versioned_register.shifts[symbol] = \
                    self.versioned_register.vsclass()
            self.versioned_register.shifts[symbol][version] = shift

        # Handle masks
        for symbol, mask in reg.masks.items():
            if symbol not in self.versioned_register.masks:
                # {symbol: {version: mask}}
                self.versioned_register.masks[symbol] = \
                    self.versioned_register.vsclass()
            self.versioned_register.masks[symbol][version] = mask

    def make(self):
        # This function accounts for new/deleted mask fields (address is
        # already accounted for with calls to set_register_at_version and
        # set_invalid_at_version, and shift doesn't have an invalid state).
        # Goes through all known revisions filling in undefined periods with
        # invalid.
        for version in self.all_versions:
            for i in range(self.naddresses):
                assert version in self.versioned_register.addresses[i]
            for symbol, mask_regmap in self.versioned_register.masks.items():
                if version not in mask_regmap:
                    mask_regmap[version] = MaskSymbol.make_invalid(symbol)
        return self.versioned_register


def make_versioned_register_map(version_registers, extended_version_checks):
    """
    Converts the version/register_map to versioned registers.

    version_registers must be of type [(version, {defines_name: value},
                                       {address_symbol: Register})]
    Returns a map of VersionedRegister {address_symbol: VersionedRegister}.
    """
    used_versions = OrderedDict(version_registers)
    # Build the master list of all registers across all revisions.
    # vreg_builder = {symbol: VersionedRegisterBuilder()}
    vreg_builder = OrderedDict()
    for ver, regmap in version_registers:
        for name in regmap:
            if name not in vreg_builder:
                for address in regmap[name].addresses:
                    assert address.name == name
                # Here we need to check for the special version address reg.
                if extended_version_checks == name:
                    vsclass = ExtendedCheckingVersionedSymbol
                else:
                    vsclass = VersionedSymbol
                vreg_builder[name] = \
                    VersionedRegisterBuilder(name,
                                             used_versions.keys(),
                                             vsclass,
                                             len(regmap[name].addresses))
            else:
                vreg_builder[name].adjust_naddresses(
                    len(regmap[name].addresses))

    # Build the set of register values for each version.
    for name in vreg_builder:
        for ver, regmap in used_versions.items():
            if name in regmap:
                vreg_builder[name].set_register_at_version(regmap[name], ver)

    return OrderedDict([(name, vreg_blder.make()) for name, vreg_blder
                        in vreg_builder.items()])


def make_ternary_value(compare_template, defs):
    """
    make_ternary_value converts a list of (version, value) pairs into a C-style
    ternary operator.

    eg,

        make_ternary_value(compare_template="(rev)",
            defs=[(4, 20), (1, 30), (0, 'INVALID_ADDRESS')])

    =>

        "((rev) >= 4 ? (20) : ((rev) >= 1 ? (30) : 'INVALID_ADDRESS'))"
    """
    # Convert to a format that makes it a bit easier to reduce.
    pairs = list(sorted([(v, f.value) for v, f in defs.items()]))

    ver, define = pairs[0]
    result = define
    for ver, define in pairs[1:]:
        result = '({0} ? {1} : {2})'.format(
            string.Template(compare_template).safe_substitute(ver=ver),
            define, result)
    return result


def calc_align_width(iterable, max_align_len=0):
    maxdeflen = 0
    if max_align_len:
        maxdeflen = max([len(k) for k in iterable])
    # Take max of user given align length and computed max define length
    return max(max_align_len, maxdeflen)


def cp_reg_to_ver_in_list(ver_registers, from_v, to_v, name):
    """ Copy reg value/masks/shifts from one rev to another. """
    for ver, r in ver_registers:
        if ver == from_v:
            reg_val = r[name]
            for to_ver, to_r in ver_registers:
                if to_ver == to_v:
                    if name in to_r:
                        to_r[name].cpy_reg(reg_val)
                    else:
                        to_r[name] = reg_val
                    return


def cp_mask_shift_in_list(ver_registers, from_v, to_v, reg_name):
    """
    Copy masks/shifts from one rev to another rev, but leave reg value as
    invalid.
    """
    for ver, reg in ver_registers:
        if ver == from_v:
            for to_ver, to_reg in ver_registers:
                if to_ver == to_v:
                    to_reg[reg_name] = copy.deepcopy(reg[reg_name])
                    to_reg[reg_name].addresses[0] = \
                        AddressSymbol.make_invalid(
                            to_reg[reg_name].addresses[0])


def consolidate_reg_address(ver_registers, req_vers):
    """
    Consolidate regster value/masks/shifts for required revs.

    It copies register values/masks/shfits from the required revs to the rest.
    """
    diff_reg_vers = {}  # All name+vers for req vers
    ver_reg_dict = {}   # Ver + regname dict
    sorted_req_vers = sorted(map(int, req_vers), reverse=True)
    req_registers = set()  # Reg names for required vers

    # Build dict for ver/regs
    for ver, reg in ver_registers:
        ver_reg_dict[ver] = set()
        for rb_reg in reg.values():
            reg_name = rb_reg.addresses[0].name
            if str(ver) in req_vers:
                req_registers.add(reg_name)
            ver_reg_dict[ver].add(reg_name)
            if reg_name not in diff_reg_vers:
                diff_reg_vers.setdefault(reg_name, set()).add(ver)
            else:
                diff_reg_vers[reg_name].add(ver)

    # Optimize the masks/shifts
    for reg_name in diff_reg_vers:
        for v in sorted_req_vers:
            if v not in diff_reg_vers[reg_name] and reg_name in req_registers:
                for f_v in sorted_req_vers:
                    if v > f_v and f_v in diff_reg_vers[reg_name]:
                        cp_mask_shift_in_list(ver_registers, f_v, v, reg_name)
                        break
                else:
                    # Need to copy from previous available rev
                    for f_v in reversed(sorted_req_vers):
                        if int(f_v) in diff_reg_vers[reg_name]:
                            cp_mask_shift_in_list(ver_registers, f_v, v,
                                                  reg_name)
                            break

    # Update the ver-reg dict for required revs
    for ver, reg in ver_registers:
        if ver in sorted_req_vers:
            for rb_reg in reg.values():
                reg_name = rb_reg.addresses[0].name
                if reg_name not in ver_reg_dict[ver]:
                    ver_reg_dict[ver].add(reg_name)

    # Cosolidate the register, copy them from the required revs
    for v in sorted_req_vers:
        for reg_name in ver_reg_dict[v]:
            for ver, reg in ver_registers:
                if ver in sorted_req_vers:
                    continue

                for req_v in sorted_req_vers:
                    if ver > req_v and reg_name in ver_reg_dict[req_v]:
                        cp_reg_to_ver_in_list(ver_registers, req_v, ver,
                                              reg_name)
                        break
                    if ver > req_v:
                        # The closest req_v doesn't have the register,
                        # leave it as invalid.
                        break
                else:
                    if reg_name in ver_reg_dict[sorted_req_vers[-1]]:
                        cp_reg_to_ver_in_list(ver_registers,
                                              sorted_req_vers[-1],
                                              ver, reg_name)


def extend_addresses(registers):
    """
    Take a list of registers and extend the number of their address definitions
    to match the maximum number of cores found in global max_cores.
    """
    global max_cores
    # Find the maximum number of cores within core identifiers
    glob_max = max(max_cores.values())
    # For each reg...
    for name, reg in registers.items():
        # For each core..
        for core in RegisterMapBuilder.core_ids:
            if max_cores[core.name] > 0:
                defined_cores = reg.get_cores(core)
                if core.numeric:
                    num_extend = glob_max
                else:
                    num_extend = 1
                reg.extend_addresses(defined_cores, num_extend, core)
                reg.addresses.sort(key=lambda x: x.symbol)


def extend_slices(registers):
    """
    Make sure we have a definition for a register in all slices
    so we can loop through slices in the code.
    This expansion takes place for any register that has _SLICEx_ somewhere in
    the name, were x is an integer.
    """
    merge_dict = {}
    slice_pat = re.compile(
        '(?P<prefix>.*_SLICE)(?P<slice>[0-9]+)(?P<postfix>_.*)')
    all_slices = range(0, MAX_SLICES)
    for name, reg in registers.items():
        m = slice_pat.match(name)
        if not m:
            continue
        cur_slice = int(m.group('slice'))
        assert cur_slice in all_slices
        for i in all_slices:
            if i == cur_slice:
                continue
            new_name = m.group('prefix') + str(i) + m.group('postfix')
            if new_name in merge_dict:
                continue
            # Create a fake register for the slice where it doesn't exist!
            # This has several assumptions about the format. If it changes
            # again, then we should make a class.
            if new_name not in registers:
                # Create a deep copy of the existing register
                # and then change some data to make it part of the
                # new slice.
                merge_dict[new_name] = copy.deepcopy(reg)
                for j, addr in enumerate(merge_dict[new_name].addresses):
                    new_addr = addr.make_invalid(addr).make_fake()
                    # Update details according to fake new reg.
                    merge_dict[new_name].addresses[j] = new_addr
                    merge_dict[new_name].addresses[j].name = new_name
                    new_sym = \
                        merge_dict[new_name].addresses[j].symbol.split('_')
                    new_sym[2] = SLICE_PREFIX + str(i)
                    new_sym = REG_SEP.join(new_sym)
                    merge_dict[new_name].addresses[j].symbol = new_sym
                    # Clear all shifts and masks.
                    merge_dict[new_name].shifts = OrderedDict()
                    merge_dict[new_name].masks = OrderedDict()

    registers.update(merge_dict)


def split_by_core(reduced, clines, compare_template, maxdeflen):
    """
    Write out register defines, paying attention to whether they are from the
    same core and thus should be merged together in a ternary value
    """
    invalids = list()
    cores_cntr = list()
    cores_pair = list()

    # Count number of register definitions
    for v, val in reduced.items():
        # Hacky... get the last character of the register prefix
        maybe_num = val.symbol.split('_')[0][-1]
        if maybe_num.isdigit():
            cores_cntr.append(maybe_num)
            cores_pair.append((v, val))
        else:
            invalids.append((v, val))

    invalids = dict(invalids)
    cores = dict(cores_pair)

    counter = Counter(cores_cntr)

    # Come across a register with a non-numeric prefix
    if len(counter.keys()) == 0:
        write_defs(clines, compare_template, maxdeflen, invalids)
        return

    # Make sure when merging value we have only one type of core
    assert len(counter.keys()) == 1

    write_defs(clines, compare_template, maxdeflen, cores)
    write_defs(clines, compare_template, maxdeflen, invalids)


def write_defs(clines, compare_template, maxdeflen, versioned_defs):
    lastsymbol = None
    for key, val in versioned_defs.items():
        if val.symbol != lastsymbol:
            clines.extend(['#define %-*s %s' %
                           (maxdeflen, val.symbol,
                            make_ternary_value(compare_template,
                                               versioned_defs))])
        lastsymbol = val.symbol


def c_register_defines(versioned_reg_map, compare_template, max_align_len):
    clines = []

    for regname, vreg in versioned_reg_map.items():

        assert vreg.name == regname
        # Align columns by max len of define symbol.
        maxdeflen = calc_align_width((f.symbol for vfield in vreg
                                      for f in vfield.values()), max_align_len)

        clines.extend(['', '/* Register {0} */'.format(vreg.name)])
        for regfield in vreg:
            reduced = regfield.make_reduced_symbol()
            # Handle the case where the symbol prefix might have changed
            # due to some HW refactoring. e.g from Core0 to PLL0.
            # (e.g. RF0_20695_PLL_XTAL_OVR1 -> RFP0_20695_PLL_XTAL_OVR1)
            split_by_core(reduced, clines, compare_template, maxdeflen)
    return clines


def c_make(versioned_defines, versioned_reg_map, destfilename, cmdline,
           compare_template, max_align_len):
    clines = []
    clines.extend(cgen.make_header(destfilename, cmdline))
    if versioned_defines:
        clines.extend(['', '/* Constants */'])
        maxdeflen = calc_align_width((f.symbol for vdef in versioned_defines
                                      for f in vdef.values()), max_align_len)
        for vdef in versioned_defines:
            # Constants must not change.
            assert len(vdef) == 1
            clines.extend(['#define %-*s %s' % (maxdeflen, f.symbol, f.value)
                           for f in vdef.values()])
    clines.extend(c_register_defines(versioned_reg_map, compare_template,
                                     max_align_len))
    clines.extend(cgen.make_footer(destfilename))
    return clines


if __name__ == '__main__':

    cmdline = sys.argv[:]
    parser = argparse.ArgumentParser(
        prog='merge_regs.py',
        usage='%(prog)s [options] regfile_1.h [regfile_2.h .. regfile_n.h]')
    parser.add_argument(
        '--always-add-macro',
        default=False,
        action='store_true',
        help='Always add macro to define symbol. Default: Add only when' +
        ' there\'s a ternary check required.')
    parser.add_argument(
        '--non-register-regex',
        default=None,
        help='Define regex for symbols that are not registers and never' +
        ' macroised. Default: All symbols assumed to be registers')
    parser.add_argument(
        '--compare-template',
        default='rev >= $ver',
        help='Comparison string. Template to use for the ternary operator.' +
        ' Default: %(default)s')
    parser.add_argument(
        '--macro-args',
        default='(rev)',
        help='Arguments when converting define to a macro.' +
        ' Default: %(default)s')
    parser.add_argument(
        '-m', '--max-align-len',
        type=int, default=0,
        help='Align columns to this length. Default: Unaligned')
    parser.add_argument(
        '-o', '--output',
        default='merged_regs.h',
        help='Write to this file. Also used as basis for include guard.' +
        ' Default: %(default)s')
    parser.add_argument(
        '--extended-version-checks',
        default=None,
        help='Identifies version register for extended revision checking' +
        ' Default: Does not add extended revision checking.')
    parser.add_argument(
        '--dont-care-values',
        default='INVALID_MASK',
        help='Values that will be ignored by verioned symbols (the' +
        ' value of the next higher version will be used). Comma separated.' +
        ' Default: %(default)s')
    parser.add_argument('--phy_rev', default='ALL', help='required phy rev')
    parser.add_argument(
        'files', nargs='+',
        help='Specify per-revision PHY/radio register definition files' +
        ' to be merged')
    args = parser.parse_args()
    # Make global list of dont care values
    dont_care_values = args.dont_care_values.split(',')
    radioid = None

    if 'radiodata' in args.files[0]:
        radioid = int(os.path.basename(args.files[0]).split('_')[0])
    elif 'phydata' in args.files[0]:
        radioid = None
    else:
        raise ValueError(
            'Expected input file to be sourced from radio or phy regs!')

    # Keep track of the number of cores that exist
    # for each CoreIdentifier with a dictionary keyed
    # by the core name. This is populated when building
    # RegisterMap for each register file.
    # The global, max_cores, is used later in
    # extend_addresses to invalidate register addresses
    # (#define as INVALID_ADDRESS) in cores for which
    # they don't exist.
    max_cores = {}
    for core in RegisterMapBuilder.core_ids:
        # Initialize number of cores for each core to 0
        max_cores[core.name] = 0

    req_rev_defined = False
    required_files = []
    if args.phy_rev == 'ALL':
        required_files = args.files
    else:
        req_rev_defined = True
        for rev_f in args.files:
            for s in args.phy_rev.split(','):
                if 'rev' + s + '.h' in rev_f:
                    required_files.append(rev_f)

    # Parse input files
    defines_regmaps = \
        [RegisterMapBuilder(
            f, required_files,
            args.non_register_regex).make(args.macro_args,
                                          args.always_add_macro)
         for f in args.files]  # For each file
    version_registers = [regmap for _, regmap in defines_regmaps]
    # For (radio) registers which exist in multiple cores, mark registers which
    # don't appear in all cores with INVALID_ADDRESS to stop build failures
    # when looping over multiple (radio) cores in PHY C code.
    for ver, registers in version_registers:
        extend_addresses(registers)

    if args.phy_rev != 'ALL':
        consolidate_reg_address(version_registers, args.phy_rev.split(','))

    # For (radio) registers which [don't] exist in multiple slices, mark
    # registers which don't appear in all slices with INVALID_ADDRESS.
    # 20700 is single slice (aux : slice1) rfem chip
    if (radioid >= 20697) and (radioid != 20700):
        for _, registers in version_registers:
            extend_slices(registers)

    # Create versioned defines. ie, {definesymbol: {version: symbol}}
    vdefmap = OrderedDict()
    versym = [x for x, _ in defines_regmaps]
    for version, defmap in versym:
        for defsym, defval in defmap.items():
            if defsym not in vdefmap:
                vdefmap[defsym] = VersionedSymbol()
            assert defsym is defval
            vdefmap[defsym][version] = defval
    vdefs = [vdef.make_reduced_symbol() for vdef in vdefmap.values()]

    # Create the versioned register map.
    vrm = make_versioned_register_map([regmap for _, regmap in defines_regmaps],
                                      args.extended_version_checks)

    # Convert to C.
    clines = c_make(vdefs, vrm, args.output, cmdline, args.compare_template,
                    args.max_align_len)
    # Write C to file.
    with open(args.output, 'w') as f:
        f.write('\n'.join(clines))
# Local Variables:
# mode: Python
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=80:cc=+1
