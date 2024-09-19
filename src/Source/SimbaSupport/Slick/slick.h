#ifndef SLICK_H
#define SLICK_H

#include <plat.h>
#include "Simba.h"

#ifndef SLICK_TYPES
#define SLICK_TYPES 20160322

ENTER_C

extern int const slick_version;

LEAVE_C

#elif SLICK_TYPES != 20160322
#   error "Simba.h:SLICK_TYPES and slick.h:SLICK_TYPES do not match"
#endif//SLICK_TYPES

//--------------|---------------|---------------|---------------
ENTER_C
#define COLTYPE_UNSIGNED(x) ((x) > DBL)

typedef enum { HUFFINESS, ENSLICK_OPT_COUNT } ENSLICK_OPT;

//--------------|---------------|---------------|---------------

ENSLICK*    enslick_create(uint ncols, COLTYPE const[], int version);
void        enslick_destroy(ENSLICK*);

// enslick_put:     Append a row of values to the ENSLICK.
//                  Use valv[col].leng = (-1) for a NULL value.
// enslick_putval:  Append a value to a column. Use leng == -1 for NULL.
// enslick_putcol:  Append a vector of values to a column.
//                  valv[i] and lenv[i] are respectively vectors of VAL.data and VAL.leng
//                  except that each value is at (valv[i] + offset)
//                  (offset) supports structured types of fixed-width fields (DATE...)
// enslick_size:    An upper bound on the size of enslick_save's output.
// enslick_save:    Exports rows as a compressed byte block.
//                  Clears the ENSLICK after saving.
//                  Returns count of bytes written to out[].
//                  Returns (-1) if columns have differing rowcounts.
//                  Returns (0) if the ENSLICK contains 0 rows.

void        enslick_put(ENSLICK*, VAL const valv[]);
void        enslick_putval(ENSLICK*, uint colnum, void const*data, int leng);
void        enslick_putcol(ENSLICK*, uint colnum, uint nrows, uint offset, void const*const*valv, int const* lenv);

uint        enslick_size(ENSLICK const*);
int         enslick_save(ENSLICK*, byte out[]);

// enslick_clear:   Discard all values. Does not free working memory.
// enslick_mem:     An approximation of memory used by internal structs.
// enslick_rows:    The number of rows inserted into the slick object,
//                  or (-1) if columns have differing rowcounts.
// enslick_set:     Set a column option. 
// enslick_dump:    Print a diagnostic dump of ENSLICK internals.
//                  If the (FILE*) is NULL, use stderr.
// enslick_uncompressed_size:
//                  Return the size, in bytes, of all the non-null data currently stored in the chunk.

void        enslick_clear(ENSLICK*);
uint        enslick_mem(ENSLICK const*);
int         enslick_rows(ENSLICK const*);
void        enslick_dump(ENSLICK const*, FILE*);
uint        enslick_uncompressed_size(ENSLICK const*);

void        enslick_set(ENSLICK*, uint colnum, ENSLICK_OPT opt, int val);

//--------------|---------------|---------------|---------------

DESLICK*    deslick_create(uint ncols, COLTYPE const[], int version);
void        deslick_destroy(DESLICK*);

// deslick_load:    Imports a byte block for row/col access.
//                  Clears the DESLICK before loading.
//                  Size can be (0).
//                  Returns (0) on success, nonzero on failure (bad data in inp).
// deslick_rows:    The number of rows in the block loaded.
// deslick_width:   The max width (in bytes) of any value in a column.
//                  An all-NULL column has width (0).
// deslick_get:     Retrieve values for a given row index.
//                  For a NULL value, this sets val[col].leng to (-1)
//                  and does not alter val[col].data[]
// deslick_map:     Populate VAL[cols,rows] for the values in the current chunk.
//                  This alters (expands) internal data if prefix compression was used.
//                  The result matrix is column-major; i.e. for a chunk with 1000 rows,
//                  row (35) col (2) is vals[(35) + (2) * 1000].

uint        deslick_load(DESLICK*, byte const*inp, uint size);
uint        deslick_rows(DESLICK const*);
uint        deslick_width(DESLICK const*, uint col);
void        deslick_get(DESLICK*, uint row, VAL[]);            
void        deslick_map(DESLICK*, VAL* vals);

uint        deslick_preload_row_count_from_chunk(byte const* inp, uint inplen);

//- - - - - - - |- - - - - - - -|- - - - - - - -|- - - - - - - -
// deslick_clear:   Discard contents; prepare for fresh load().
// deslick_dump:    Print a diagnostic dump of DESLICK internals
// deslick_mem:     A close approximation of memory used by internal structs.
// deslick_stats:   Report packed/unpacked bytecounts.
// deslick_uncompressed_size:
//                  Return the size, in bytes, of all the non-null data currently stored in the chunk.

typedef struct {
    ubig    packed;     // Total bytes passed to deslick_load.
    ubig    unpacked;   // Total bytes returned by deslick_get.
} DESLICK_STATS;

void        deslick_clear(DESLICK*);
void        deslick_dump(DESLICK const*, FILE*);
uint        deslick_mem(DESLICK const*);
void        deslick_stats(DESLICK*, DESLICK_STATS*);
uint        deslick_uncompressed_size(DESLICK const*);

//--------------|---------------|---------------|---------------
// These are a convenience for tools that use slick.

extern char const* slick_type_names[];  // e.g. "I64"
extern char const  slick_type_codes[];  // e.g. 'd'
extern uint const  slick_type_width[];  // sizeof(type) or 0 for ETC

LEAVE_C

#endif//SLICK_H
