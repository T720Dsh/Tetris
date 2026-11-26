# Mode record file safety

LoadRecords previously used Atoi/Atof directly and accepted malformed values, negatives and non-finite times after only checking the mode ordinal. Added strict TetrisRecordValidation: exact three fields, strict score/line decimal integers, finite non-negative time capped at one year, rejected rows preserve existing initialized arrays. Arrays now initialize with explicit zero values before parsing. Existing valid `mode=score,lines,time` text remains supported; no user records are deleted or rewritten during load.

T2_records_build.log succeeded; T2_records_tests.log has43 project tests Success, TEST COMPLETE EXIT CODE=0. Initial invalid records are pure parser fixtures; no user Saved/records.ini modified.
