#!/usr/bin/env python3
# Copyright 2015 The PDFium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os

import common
import pngdiffer


def _ParseExtraOptions(tokens):
  flags = []
  for token in tokens:
    if token.startswith('--'):
      flags.append(token)
    elif token.startswith('delta='):
      flags.append(f'--max-delta={token.split("=", 1)[1]}')
    elif token.startswith('mse='):
      flags.append(f'--max-mse={token.split("=", 1)[1]}')
    elif token.startswith('win_mse='):
      flags.append(f'--max-window-mse={token.split("=", 1)[1]}')
    elif token.startswith('win_size='):
      flags.append(f'--window-size={token.split("=", 1)[1]}')
  return flags


class Suppressor:

  def __init__(self, finder, features, js_disabled, xfa_disabled,
               rendering_option):
    self.has_v8 = not js_disabled and 'V8' in features
    self.has_xfa = not js_disabled and not xfa_disabled and 'XFA' in features
    self.has_rust_decoders = ('RUST_BMP' in features or
                              'RUST_JPEG' in features or 'RUST_PNG' in features)
    self.rendering_option = rendering_option
    self.suppression_set = self._LoadSuppressedSet('SUPPRESSIONS', finder)
    self.image_suppression_set = self._LoadSuppressedSet(
        'SUPPRESSIONS_IMAGE_DIFF', finder)
    self.exact_matching_suppression_dict = self._LoadSuppressedDict(
        'SUPPRESSIONS_EXACT_MATCHING', finder)

  def _LoadSuppressedSet(self, suppressions_filename, finder):
    v8_option = "v8" if self.has_v8 else "nov8"
    xfa_option = "xfa" if self.has_xfa else "noxfa"
    with open(os.path.join(finder.TestingDir(), suppressions_filename)) as f:
      os_name = common.os_name()
      mac_platform = common.mac_platform() if os_name == 'mac' else None
      return set(
          self._FilterSuppressions(os_name, mac_platform, v8_option, xfa_option,
                                   self.rendering_option,
                                   self._ExtractSuppressions(f)))

  def _LoadSuppressedDict(self, suppressions_filename, finder):
    v8_option = "v8" if self.has_v8 else "nov8"
    xfa_option = "xfa" if self.has_xfa else "noxfa"
    with open(os.path.join(finder.TestingDir(), suppressions_filename)) as f:
      os_name = common.os_name()
      mac_platform = common.mac_platform() if os_name == 'mac' else None
      result = {}
      for item in self._ExtractSuppressions(f):
        if self._MatchSuppression(item, os_name, mac_platform, v8_option,
                                  xfa_option, self.rendering_option):
          filename = item[0]
          result[filename] = _ParseExtraOptions(item[5:])
      return result

  def _ExtractSuppressions(self, f):
    return [
        y.split() for y in [x.split('#')[0].strip() for x in f.readlines()] if y
    ]

  def _FilterSuppressions(self, os_name, mac_platform, js, xfa,
                          rendering_option, unfiltered_list):
    return [
        x[0] for x in unfiltered_list if self._MatchSuppression(
            x, os_name, mac_platform, js, xfa, rendering_option)
    ]

  @staticmethod
  def _MatchOs(os_name, mac_platform, os_column):
    if '*' in os_column or os_name in os_column:
      return True
    if os_name == 'mac':
      assert mac_platform
      return f'{os_name}_{mac_platform}' in os_column
    return False

  def _MatchSuppression(self, item, os_name, mac_platform, js, xfa,
                        rendering_option):
    os_column = item[1].split(",")
    js_column = item[2].split(",")
    xfa_column = item[3].split(",")
    rendering_option_column = item[4].split(",")
    return (Suppressor._MatchOs(os_name, mac_platform, os_column) and
            ('*' in js_column or js in js_column) and
            ('*' in xfa_column or xfa in xfa_column) and
            ('*' in rendering_option_column or
             rendering_option in rendering_option_column))

  def IsResultSuppressed(self, input_filename):
    if input_filename in self.suppression_set:
      print("%s result is suppressed" % input_filename)
      return True
    return False

  def IsExecutionSuppressed(self, input_filepath):
    if "xfa_specific" in input_filepath and not self.has_xfa:
      print("%s execution is suppressed" % input_filepath)
      return True
    return False

  def IsImageDiffSuppressed(self, input_filename):
    if input_filename in self.image_suppression_set:
      print("%s image diff comparison is suppressed" % input_filename)
      return True
    return False

  def GetImageMatchingAlgorithm(self, input_filename):
    if input_filename in self.exact_matching_suppression_dict:
      print(f"{input_filename} image diff comparison is fuzzy")
      return (pngdiffer.FUZZY_MATCHING,
              self.exact_matching_suppression_dict[input_filename])
    if self.has_rust_decoders:
      print(f"{input_filename} image diff comparison is fuzzy")
      return (pngdiffer.FUZZY_MATCHING, [])
    return (pngdiffer.EXACT_MATCHING, [])
