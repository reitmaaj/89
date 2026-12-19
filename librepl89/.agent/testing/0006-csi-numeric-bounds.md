# CSI numeric bounds

When an unrecognized terminal CSI sequence contains a decimal parameter larger than INT_MAX, consume the sequence without signed overflow or accidental recognition as a valid key. A subsequent ordinary key remains decodable.
