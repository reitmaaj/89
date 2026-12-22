# Finite builder integer portability

## Representable table lengths

Given a finite builder whose public identifier and immutable table count
types remain unsigned long, when a table grows, then an append that would
exceed the representable count returns CAT89_NOMEM without mutation.
An ordinary append preserves the existing identifier numbering. Validation
uses the native vector index type, and finalization preserves the checked
table lengths on each supported data model.
