/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:56 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/06 17:25:57 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	cmp_request(t_request a, t_request b, t_scheduler type)
{
	if (type == FIFO)
		return (a.priority < b.priority);
	
	if (a.priority != b.priority)
		return (a.priority < b.priority);
		
	// LIVE TEST MODIFICATION: Tie-breaker for EDF
	// "prefer higher coder_id on equal deadlines"
	return (a.coder_id > b.coder_id); 
}

void	heap_insert(t_heap *heap, t_request req, t_scheduler type)
{
	int			curr;
	int			parent;
	t_request	tmp;

	curr = heap->size;
	heap->size++;
	heap->requests[curr] = req;
	while (curr > 0)
	{
		parent = (curr - 1) / 2;
		if (cmp_request(heap->requests[curr], heap->requests[parent], type))
		{
			tmp = heap->requests[curr];
			heap->requests[curr] = heap->requests[parent];
			heap->requests[parent] = tmp;
			curr = parent;
		}
		else
			break ;
	}
}

t_request	heap_extract(t_heap *heap, t_scheduler type)
{
	t_request	extracted;
	t_request	tmp;
	int			curr;
	int			smallest;

	extracted = heap->requests[0];
	heap->size--;
	heap->requests[0] = heap->requests[heap->size];
	curr = 0;
	while (2 * curr + 1 < heap->size)
	{
		smallest = 2 * curr + 1;
		if (smallest + 1 < heap->size && cmp_request(
			heap->requests[smallest + 1], heap->requests[smallest], type))
			smallest++;
		if (cmp_request(heap->requests[smallest], heap->requests[curr], type))
		{
			tmp = heap->requests[curr];
			heap->requests[curr] = heap->requests[smallest];
			heap->requests[smallest] = tmp;
			curr = smallest;
		}
		else
			break ;
	}
	return (extracted);
}