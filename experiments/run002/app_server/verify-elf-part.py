#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Resolve one direct compiler split of the same no-argument method."""
import re


def own_part(listing, source, method):
    # The wrapper must explicitly branch to its own uniquely addressed
    # .part.N label. Never search arbitrary clones for the desired call.
    part = r'<' + re.escape(method) + r'\(\) \[clone \.part\.[0-9]+\]>'
    edges = re.findall(r'(?m)\b(?:call|jmp)\s+([0-9a-f]+) ('+part+r')$', source)
    if len(edges) != 1:
        raise ValueError('missing or ambiguous direct same-method clone: '+method)
    addr, target = edges[0]
    labels = re.findall(r'(?m)^([0-9a-f]+) '+re.escape(target)+r':$', listing)
    if len(labels) != 1 or int(labels[0], 16) != int(addr, 16):
        raise ValueError('unbound same-method clone: '+method)
    return listing.split(labels[0]+' '+target+':', 1)[1].split('\n\n', 1)[0]
