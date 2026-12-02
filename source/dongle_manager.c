/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_manager.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:30 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:25:59 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static t_request	get_request(t_coder *coder)
{
	t_request	req;

	req.coder_id = coder->id;
	req.arrival = get_time();
	if (coder->params->scheduler == FIFO)
		req.priority = req.arrival;
	else
	{
		pthread_mutex_lock(&coder->coder_mutex);
		req.priority = coder->last_compile_start
			+ coder->params->time_to_burnout;
		pthread_mutex_unlock(&coder->coder_mutex);
	}
	return (req);
}

static void	sync_pair(t_coder *coder, t_dongle **a, t_dongle **b, int lock)
{
	if (coder->left_dongle->id < coder->right_dongle->id)
	{
		*a = coder->left_dongle;
		*b = coder->right_dongle;
	}
	else
	{
		*a = coder->right_dongle;
		*b = coder->left_dongle;
	}
	if (lock)
	{
		pthread_mutex_lock(&(*a)->mutex);
		pthread_mutex_lock(&(*b)->mutex);
	}
	else
	{
		pthread_mutex_unlock(&(*b)->mutex);
		pthread_mutex_unlock(&(*a)->mutex);
	}
}

static int	can_claim(t_coder *coder, t_dongle *dongle)
{
	return (dongle->status == STATUS_AVAILABLE
		&& dongle->heap.requests[0].coder_id == coder->id
		&& get_time() >= dongle->last_release_time
		+ coder->params->dongle_cooldown);
}

int	take_dongles(t_coder *coder)
{
	t_dongle	*first;
	t_dongle	*second;

	sync_pair(coder, &first, &second, 1);
	heap_insert(&first->heap, get_request(coder), coder->params->scheduler);
	heap_insert(&second->heap, get_request(coder), coder->params->scheduler);
	while (check_stop(coder) == 0)
	{
		if (can_claim(coder, first) && can_claim(coder, second))
		{
			heap_extract(&first->heap, coder->params->scheduler);
			heap_extract(&second->heap, coder->params->scheduler);
			first->status = STATUS_USING;
			second->status = STATUS_USING;
			sync_pair(coder, &first, &second, 0);
			print_status(coder, "has taken a dongle");
			return (print_status(coder, "has taken a dongle"), 0);
		}
		sync_pair(coder, &first, &second, 0);
		usleep(200);
		sync_pair(coder, &first, &second, 1);
	}
	return (sync_pair(coder, &first, &second, 0), 1);
}

void	return_dongles(t_coder *coder)
{
	pthread_mutex_lock(&coder->left_dongle->mutex);
	coder->left_dongle->status = STATUS_AVAILABLE;
	coder->left_dongle->last_release_time = get_time();
	pthread_cond_broadcast(&coder->left_dongle->cond);
	pthread_mutex_unlock(&coder->left_dongle->mutex);
	pthread_mutex_lock(&coder->right_dongle->mutex);
	coder->right_dongle->status = STATUS_AVAILABLE;
	coder->right_dongle->last_release_time = get_time();
	pthread_cond_broadcast(&coder->right_dongle->cond);
	pthread_mutex_unlock(&coder->right_dongle->mutex);
}
