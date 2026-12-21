# $ Copyright Broadcom $
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>

"""
This helper module parses Antenna Gain from blob data.
"""

from dump_cmn_lib import blob_unpack, str_strip, struct


class AntgainParser:
    """
    Parse antenna gain contained in the blob data file.

    Public attributes:
    antgain:  OrderedDict, containing antenna gain data
    """

    VERSION = 'v1.2'
    MAGIC = b'ATGN'
    TITLE_LEN = 64
    CREATION_LEN = 64
    STR_START_FREQ = 'START FREQ(MHz)'
    STR_END_FREQ = 'END FREQ(MHz)'
    STR_CORR_GAIN = 'CORR GAIN(dBi)'
    STR_UNCORR_GAIN = 'UNCORR GAIN(dBi)'
    STR_INDIV_ANTGAIN = 'INDIV ANTGAIN(dBi)'
    STR_ANTNUM = 'NUM ANT'
    ANTGAIN_TLV_6G_VALUES = 0
    ANTGAIN_TLV_EOF = 1
    ANTGAIN_BIN_FORMAT_V2 = 2
    ANTGAIN_BIN_FORMAT_V3 = 3

    def __init__(self, blob):
        """ Class constuctor, parse blob data and populate antgain. """

        # Use offset to traverse blob data, first find antgain segment.
        self._offset = blob.find(AntgainParser.MAGIC)
        if (self._offset < 0 or
                (blob.find(AntgainParser.MAGIC, self._offset + 1) >= 0)):
            raise RuntimeError('Platform Config Blob shall contain '
                               'exactly one AntGain segment')
        self._offset += len(AntgainParser.MAGIC)

        # Get header.
        self.antgain = {}
        self.antgain['FORMAT'], self._offset = (blob_unpack
                                                (blob, self._offset, 'H'))
        self.antgain['FLAGS'], self._offset = (blob_unpack
                                               (blob, self._offset, 'H'))
        title, self._offset = (blob_unpack
                               (blob, self._offset,
                                '%ds' % AntgainParser.TITLE_LEN))
        created, self._offset = (blob_unpack
                                 (blob, self._offset,
                                  '%ds' % AntgainParser.CREATION_LEN))
        self.antgain['TITLE'] = str_strip(title.decode())
        self.antgain['CREATED'] = str_strip(created.decode())

        if self.antgain['FORMAT'] == AntgainParser.ANTGAIN_BIN_FORMAT_V3:
            self.antgain['NUM_ANT'], self._offset = (
                blob_unpack(blob, self._offset, 'H'))

        self._parse_antgain_tlvs(blob)

    def _parse_antgain_tlvs(self, blob):
        """ Parse antenna gain tlvs from blob and fill dictionaries. """

        self.antgain['6G ANTGAINS'] = {}
        idx = 0

        while self._offset + 3 < len(blob):
            # Get tlv header and sanity test.
            tlv_id, self._offset = blob_unpack(blob, self._offset, 'H')
            tlv_len, self._offset = blob_unpack(blob, self._offset, 'H')
            if (tlv_len + self._offset) >= len(blob):
                break

            # Parse tlv data.
            if tlv_id == AntgainParser.ANTGAIN_TLV_6G_VALUES:
                newdict = {}
                newdict[AntgainParser.STR_START_FREQ], self._offset = \
                    blob_unpack(blob, self._offset, 'H')
                newdict[AntgainParser.STR_END_FREQ], self._offset = \
                    blob_unpack(blob, self._offset, 'H')

                if self.antgain['FORMAT'] < \
                        AntgainParser.ANTGAIN_BIN_FORMAT_V3:
                    conv_corr, self._offset = blob_unpack(
                        blob, self._offset, 'h')
                    conv_uncorr, self._offset = blob_unpack(
                        blob, self._offset, 'h')

                    # Divide gains by 100 to get actual dBi values.
                    newdict[AntgainParser.STR_CORR_GAIN] = conv_corr / 100
                    newdict[AntgainParser.STR_UNCORR_GAIN] = conv_uncorr / 100
                else:
                    num_ants = self.antgain['NUM_ANT']
                    conv_corrs = struct.unpack_from(
                        '<{}h'.format(num_ants - 1), blob, self._offset)
                    self._offset += (len(conv_corrs) * 2)
                    conv_uncorrs = struct.unpack_from(
                        '<{}h'.format(num_ants - 1), blob, self._offset)
                    self._offset += (len(conv_uncorrs) * 2)
                    newdict[AntgainParser.STR_CORR_GAIN] = [
                        (conv_corr / 100) for conv_corr in conv_corrs]
                    newdict[AntgainParser.STR_UNCORR_GAIN] = [
                        (conv_uncorr / 100) for conv_uncorr in conv_uncorrs]

                # Get the gain value of individual antennas.
                if self.antgain['FORMAT'] == \
                        AntgainParser.ANTGAIN_BIN_FORMAT_V2:
                    indiv_ags = struct.unpack_from('<2h', blob, self._offset)
                    self._offset += 4
                    newdict[AntgainParser.STR_INDIV_ANTGAIN] = [
                        (indiv_ag / 100) for indiv_ag in indiv_ags]
                elif self.antgain['FORMAT'] == \
                        AntgainParser.ANTGAIN_BIN_FORMAT_V3:
                    indiv_ags = struct.unpack_from(
                        '<{}h'.format(num_ants), blob, self._offset)
                    self._offset += (len(indiv_ags) * 2)
                    newdict[AntgainParser.STR_INDIV_ANTGAIN] = [
                        (indiv_ag / 100) for indiv_ag in indiv_ags]

                # Add dictionary to the top-level dictionary.
                self.antgain['6G ANTGAINS']['SUBBAND' + str(idx)] = newdict
                idx += 1
            elif tlv_id == AntgainParser.ANTGAIN_TLV_EOF:
                break
            else:
                raise ValueError(f'Invalid tlv id {tlv_id}')


# Local Variables:
# mode: Python
# indent-tabs-mode: nil
# python-indent: 4
# End:
#
# vim: sw=4:et:tw=79:cc=+1
