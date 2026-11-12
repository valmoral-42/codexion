/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_manager.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:30 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/12 17:11:38 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static t_request	get_request(t_coder *coder)
{
	t_request	req;

	req.coder_id = coder->id;
	if (coder->params->scheduler == FIFO)
		req.priority = get_time();
	else
	{
		pthread_mutex_lock(&coder->mutex);
		req.priority = coder->last_compile_start
			+ coder->params->time_to_burnout;
		pthread_mutex_unlock(&coder->mutex);
	}
	return (req);
}

static void	request_dongle(t_coder *c, t_dongle *d)
{
	pthread_mutex_lock(&d->mutex);
	heap_insert(&d->heap, get_request(c), c->params->scheduler);
	while (check_stop(c) == 0)
	{
		if (d->status == STATUS_AVAILABLE
			&& d->heap.requests[0].coder_id == c->id)
		{
			if (get_time() >= d->last_release_time + c->params->dongle_cooldown)
				break ;
			pthread_mutex_unlock(&d->mutex);
			usleep(500);
			pthread_mutex_lock(&d->mutex);
		}
		else
			pthread_cond_wait(&d->cond, &d->mutex);
	}
	if (check_stop(c) == 0)
	{
		heap_extract(&d->heap, c->params->scheduler);
		d->status = STATUS_USING;
	}
	pthread_mutex_unlock(&d->mutex);
}

static void	release_dongle(t_dongle *dongle)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->status = STATUS_AVAILABLE;
	dongle->last_release_time = get_time();
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

int	take_dongles(t_coder *coder)
{
	if (coder->id % 2 == 0)
	{
		request_dongle(coder, coder->left_dongle);
		print_status(coder, "has taken a dongle");
		request_dongle(coder, coder->right_dongle);
		print_status(coder, "has taken a dongle");
	}
	else
	{
		request_dongle(coder, coder->right_dongle);
		print_status(coder, "has taken a dongle");
		request_dongle(coder, coder->left_dongle);
		print_status(coder, "has taken a dongle");
	}
	if (check_stop(coder) == 1)
	{
		return_dongles(coder);
		return (1);
	}
	return (0);
}

void	return_dongles(t_coder *coder)
{
	release_dongle(coder->left_dongle);
	release_dongle(coder->right_dongle);
}
