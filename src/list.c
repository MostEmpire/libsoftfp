/*
 * list.c -- a Contiki-style singly linked list.
 *
 * Telink's addition to the soft-float library. Adapted from Contiki's
 * lib/list.c: list_add() does not first take the item off the list,
 * list_pop() returns the new head rather than the removed item, and
 * list_item_next() is not provided.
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

#include <stddef.h>
#include "list.h"

/* Make `list' empty. */
void list_init(list_t list)
{
	*list = NULL;
}

/* The first item of `list', or NULL when it is empty. */
void *list_head(list_t list)
{
	return *list;
}

/* Make `dest' share `src''s items. The items are not copied. */
void list_copy(list_t dest, list_t src)
{
	*dest = *src;
}

/* The last item of `list', or NULL when it is empty. */
void *list_tail(list_t list)
{
	struct list *l;

	if (*list == NULL) {
		return NULL;
	}

	for (l = *list; l->next != NULL; l = l->next)
		;

	return l;
}

/*
 * Append `item' to the end of `list'. Unlike later Contiki releases, this
 * does not first take `item' off the list, so `item' must not already be on
 * it.
 */
void list_add(list_t list, void *item)
{
	struct list *l = *list;

	((struct list *)item)->next = NULL;

	if (l == NULL) {
		*list = item;
	} else {
		while (l->next != NULL) {
			l = l->next;
		}
		l->next = item;
	}
}

/* Put `item' at the front of `list'. */
void list_push(list_t list, void *item)
{
	((struct list *)item)->next = *list;
	*list = item;
}

/*
 * Remove the last item of `list' and return it; NULL when it is empty.
 */
void *list_chop(list_t list)
{
	struct list *h = *list, *l, *r;

	if (h == NULL) {
		return NULL;
	}
	if (h->next == NULL) {
		*list = NULL;
		return h;
	}

	for (l = h; l->next->next != NULL; l = l->next)
		;

	r = l->next;
	l->next = NULL;

	return r;
}

/*
 * Remove the first item of `list'. Unlike Contiki's, this returns the new
 * head (the item after the one removed, NULL when the list is now or was
 * already empty), not the item taken off.
 */
void *list_pop(list_t list)
{
	if (*list != NULL) {
		*list = ((struct list *)*list)->next;
	}

	return *list;
}

/* Take `item' off `list' if it is on it, and clear its `next'. */
void list_remove(list_t list, void *item)
{
	struct list *l, *r;

	if (*list == NULL) {
		return;
	}

	r = NULL;
	for (l = *list; l != NULL; l = l->next) {
		if (l == item) {
			if (r == NULL) {
				*list = l->next;
			} else {
				r->next = l->next;
			}
			l->next = NULL;
			return;
		}
		r = l;
	}
}

/* The number of items on `list'. */
int list_length(list_t list)
{
	struct list *l;
	int n = 0;

	l = *list;
	while (l != NULL) {
		l = l->next;
		++n;
	}

	return n;
}

/*
 * Insert `newitem' after `previtem' on `list', or at the front when
 * `previtem' is NULL.
 */
void list_insert(list_t list, void *previtem, void *newitem)
{
	if (previtem == NULL) {
		list_push(list, newitem);
	} else {
		((struct list *)newitem)->next = ((struct list *)previtem)->next;
		((struct list *)previtem)->next = newitem;
	}
}
