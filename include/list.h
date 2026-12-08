/*
 * list.h -- the singly linked list of list.c.
 *
 * Contiki's lib/list.h API. A list is the address of a pointer to its first
 * item, and every item starts with a `next' pointer, so any struct whose
 * first member is a `struct list *' can be put on one.
 *
 * aligned(4) keeps the word access to `next' in a build that passes
 * -fpack-struct (see sf_types.h).
 */

/*
 * Copyright (c) 2004, Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Author: Adam Dunkels <adam@sics.se>
 */

#ifndef LIST_H
#define LIST_H

/* A list: the address of the pointer to its first item. */
typedef void **list_t;

/* The link every list item starts with. */
struct list {
	struct list *next;
} __attribute__((aligned(4)));

/* Make a list empty. */
void  list_init(list_t list);
/* The first item, or NULL. */
void *list_head(list_t list);
/* Make dest share src's items (the items are not copied). */
void  list_copy(list_t dest, list_t src);
/* The last item, or NULL. */
void *list_tail(list_t list);
/* Append an item that is not on the list. */
void  list_add(list_t list, void *item);
/* Put an item that is not on the list at the front. */
void  list_push(list_t list, void *item);
/* Remove and return the last item, or NULL. */
void *list_chop(list_t list);
/* Remove the first item and return the new first item, or NULL. */
void *list_pop(list_t list);
/* Take an item off the list if it is on it. */
void  list_remove(list_t list, void *item);
/* The number of items. */
int   list_length(list_t list);
/* Insert newitem after previtem, or at the front when previtem is NULL. */
void  list_insert(list_t list, void *previtem, void *newitem);

#endif
