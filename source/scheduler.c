/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:56 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/01 19:47:51 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	cmp_request(t_request a, t_request b, t_scheduler type)
{
	if (type == FIFO)
		return (a.priority < b.priority);
	if (a.priority != b.priority)
		return (a.priority < b.priority);
	if (a.arrival != b.arrival)
		return (a.arrival < b.arrival);
	return (a.coder_id < b.coder_id);
}

void	heap_insert(t_heap *heap, t_request req, t_scheduler type)
{
	int			child;
	int			parent;
	t_request	tmp;

	child = heap->size;
	heap->size++;
	heap->requests[child] = req;
	while (child > 0)
	{
		parent = (child - 1) / 2;
		if (cmp_request(heap->requests[child], heap->requests[parent], type))
		{
			tmp = heap->requests[child];
			heap->requests[child] = heap->requests[parent];
			heap->requests[parent] = tmp;
			child = parent;
		}
		else
			break ;
	}
}

t_request	heap_extract(t_heap *heap, t_scheduler type)
{
	t_request	extracted;
	t_request	tmp;
	int			parent;
	int			smallest;

	extracted = heap->requests[0];
	heap->requests[0] = heap->requests[--heap->size];
	parent = 0;
	while (2 * parent + 1 < heap->size)
	{
		smallest = 2 * parent + 1;
		if (smallest + 1 < heap->size && cmp_request(
				heap->requests[smallest + 1], heap->requests[smallest], type))
			smallest++;
		if (cmp_request(heap->requests[smallest], heap->requests[parent], type))
		{
			tmp = heap->requests[parent];
			heap->requests[parent] = heap->requests[smallest];
			heap->requests[smallest] = tmp;
			parent = smallest;
		}
		else
			break ;
	}
	return (extracted);
}
